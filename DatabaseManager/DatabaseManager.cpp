#include "DatabaseManager/DatabaseManager.hpp"

#include <iostream>
#include <mysqlx/xdevapi.h>
#include <vector>
#include <string>
#include <sodium.h>

DatabaseManager::DatabaseManager(const std::string& database_url, const std::string& schema) : sess(nullptr), schema_name(schema) {
    try {
        sess = new mysqlx::Session(database_url);
        std::cout << "Connected to the database.\n";
    } catch (const mysqlx::Error& err) {
        std::cerr << "Database connection error: " << err << '\n';
    }
}

DatabaseManager::~DatabaseManager() {
    if (sess) {
        sess->close();
        delete sess;
    }
}

bool DatabaseManager::isConnected() const noexcept {
    return sess != nullptr;
}

bool DatabaseManager::insertUser(const std::string& username, const std::string& pass) {
    if (!isConnected()) return false;

    // Argon2id hash; the salt and cost parameters are embedded in the result string
    char hashed[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(hashed, pass.c_str(), pass.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        std::cerr << "Password hashing failed (out of memory)" << '\n';
        return false;
    }

    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        sess->sql("INSERT INTO " + schema_name + ".users (username, pw) VALUES (?, ?)").bind(username, std::string(hashed)).execute();
        return true;
    } catch (const mysqlx::Error& err) {
        std::cerr << "Insert user error: " << err << '\n';
        return false;
    }
}

bool DatabaseManager::userExists(const std::string& username) const {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        auto res = sess->sql("SELECT COUNT(*) FROM " + schema_name + ".users WHERE username = ?").bind(username).execute();
        auto row = res.fetchOne();
        return row[0].get<int>() != 0;
    } catch (const mysqlx::Error& err) {
        std::cerr << "User exists check error: " << err << '\n';
        return false;
    }
}

bool DatabaseManager::validateUser(const std::string& username, const std::string& pass) const {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        auto res = sess->sql("SELECT pw FROM " + schema_name + ".users WHERE username = ?").bind(username).execute();

        if (res.count() == 0) {
            return false;
        }

        mysqlx::Row row = res.fetchOne();
        const std::string stored_hash = row[0].get<std::string>();

        return crypto_pwhash_str_verify(stored_hash.c_str(), pass.c_str(), pass.size()) == 0;
    } catch (const mysqlx::Error& err) {
        std::cerr << "Validate user error: " << err << '\n';
        return false;
    }
}

bool DatabaseManager::areContactFriends(const int userId1, const int userId2) const {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql(
            "SELECT COUNT(*) FROM " + schema_name + ".contacts " + "WHERE ((userId1 = ? AND userId2 = ?) OR (userId1 = ? AND userId2 = ?)) AND areTheyFriends = TRUE")
            .bind(userId1, userId2, userId2, userId1).execute();

        mysqlx::Row row = result.fetchOne();
        return row[0].get<int>() != 0;
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "Check contacts error: " << err << std::endl;
        return false;
    }
}

bool DatabaseManager::addContactFriends(const int userId1, const int userId2) {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

        try {
            // are they friends already ?
            if(areContactFriends(userId1, userId2)) return true;

            // add them as contacts
            sess->sql("INSERT INTO " + schema_name + ".contacts (userId1, userId2, areTheyFriends) VALUES (?, ?, FALSE)").bind(userId1, userId2).execute();

            std::cout << "Contact added between userId1 " << userId1 << " and userId2 " << userId2 << std::endl;
            return true;
            
        } catch (const mysqlx::Error &err) {
            std::cerr << "Add contact error: " << err << std::endl;
            return false;
        }
}


std::vector<std::string> DatabaseManager::getUserFriends(int userId) {
    std::vector<std::string> contacts;
    if (!isConnected()) return contacts;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql("SELECT u.username FROM " + schema_name + ".users u " + "INNER JOIN " + schema_name + ".contacts c " + 
            "ON (c.friendId1 = ? AND c.friendId2 = u.id) OR (c.friendId2 = ? AND c.friendId1 = u.id)").bind(userId, userId).execute();

        for (mysqlx::Row row : result) {
            contacts.push_back(row[0].get<std::string>());
        }
            
        } catch (const mysqlx::Error &err) {
            std::cerr << "Get user contacts error: " << err << std::endl;
        }

        return contacts;
}

int DatabaseManager::insertPrivateMessage(int from_user_id, int to_user_id, const std::string& message) {
    if (!isConnected()) {
        std::cerr << "No database connection" << std::endl;
        return -1;
    }
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        // insert into messages table
        sess->sql("INSERT INTO " + schema_name + ".messages (message) VALUES (?)").bind(message).execute();

        // get the last message ID
        mysqlx::SqlResult result = sess->sql("SELECT LAST_INSERT_ID()").execute();
        mysqlx::Row row = result.fetchOne();
        int message_id = row[0].get<int>();

        // Insert into privateMessages table
        sess->sql("INSERT INTO " + schema_name + ".privateMessages (id_From, id_of_msg, id_To) " + "VALUES (?, ?, ?)")
        .bind(from_user_id, message_id, to_user_id).execute();

        std::cout << "Private message inserted with ID: " << message_id << std::endl;
        return message_id;
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "Insert private message error: " << err << std::endl;
        return -1;
    }
}

int DatabaseManager::createGroup(const std::string& group_name, const int creator_user_id) {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        sess->sql("INSERT INTO " + schema_name + ".groups1 (name_group) VALUES (?)").bind(group_name).execute();

        const int group_id = sess->sql("SELECT LAST_INSERT_ID()").execute().fetchOne()[0].get<int>();

        sess->sql("INSERT INTO " + schema_name + ".group_members (group_id, user_id) VALUES (?, ?)").bind(group_id, creator_user_id).execute();

        return group_id;
    } catch (const mysqlx::Error& err) {
        std::cerr << "Error when making group: " << err << '\n';
        return false;
    }
}

bool DatabaseManager::isUserInGroup(int group_id, int user_id) {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        auto res = sess->sql("SELECT 1 FROM " + schema_name + ".group_members WHERE group_id = ? AND user_id = ?").bind(group_id, user_id).execute();

        return res.count() > 0;
    } catch (const mysqlx::Error& err) {
        std::cerr << "isUserInGroup error: " << err << '\n';
        return false;
    }
}

bool DatabaseManager::addUserToGroup(int group_id, int user_id) {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        sess->sql("INSERT INTO " + schema_name + ".group_members (group_id, user_id) VALUES (?, ?)").bind(group_id, user_id).execute();
        return true;
    }
    catch (const mysqlx::Error& err) {
        std::cerr << "Error when adding user + " << user_id << " to group: " << err << '\n';
        return false;
    }
}


int DatabaseManager::insertGroupMessage(int group_id, int sender_id, const std::string& content) {
    if (!isConnected()) return -1;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        sess->sql("INSERT INTO " + schema_name + ".messages (message) VALUES (?)").bind(content).execute();

        int msg_id = sess->sql("SELECT LAST_INSERT_ID()").execute().fetchOne()[0].get<int>();

        sess->sql("INSERT INTO " + schema_name + ".group_messages (group_id, message_id, sender_id) VALUES (?, ?, ?)").bind(group_id, msg_id, sender_id).execute();
        return msg_id;
    }
    catch (const mysqlx::Error& err) {
        std::cerr << "insertGroupMessage error: " << err << '\n';
        return -1;
    }
}


DatabaseManager::MessageRecord DatabaseManager::getMessageById(const int id_of_msg) const {
    MessageRecord def;
    if (!isConnected()) return def;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql(
            "SELECT pm.id_of_msg, pm.id_From, pm.id_To, "
            "u1.username as from_username, u2.username as to_username, "
            "m.message, m.timeofMessage "
            "FROM " + schema_name + ".privateMessages pm "
            "INNER JOIN " + schema_name + ".messages m ON pm.id_of_msg = m.id_of_msg "
            "INNER JOIN " + schema_name + ".users u1 ON pm.id_From = u1.id "
            "INNER JOIN " + schema_name + ".users u2 ON pm.id_To = u2.id "
            "WHERE pm.id_of_msg = ?").bind(id_of_msg).execute();

        if (result.count() == 0) {
            return def;
        }

        mysqlx::Row row = result.fetchOne();
        MessageRecord msg;
        msg.id = row[0].get<int>();
        msg.from_user_id = row[1].get<int>();
        msg.to_user_id = row[2].get<int>();
        msg.from_username = row[3].get<std::string>();
        msg.to_username = row[4].get<std::string>();
        msg.content = row[5].get<std::string>();
        msg.timestamp = row[6].get<std::string>();

        return msg;
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "getMessageByID error: " << err << std::endl;
        return def;
    }
}

std::vector<DatabaseManager::MessageRecord> DatabaseManager::getPrivateMessagesBetweenTwo(const int userId1, const int userId2) const {
    std::vector<MessageRecord> messages;
    if (!isConnected()) return messages;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql(
            "SELECT "
            "pm.id_of_msg, "
            "pm.id_From, "
            "pm.id_To, "
            "u1.username AS from_username, "
            "u2.username AS to_username, "
            "m.message, "
            "DATE_FORMAT(m.timeofMessage, '%d-%m-%Y %H:%i:%s') AS ts "
            "FROM " + schema_name + ".privateMessages pm "
            "INNER JOIN " + schema_name + ".messages m ON pm.id_of_msg = m.id_of_msg "
            "INNER JOIN " + schema_name + ".users u1 ON pm.id_From = u1.id "
            "INNER JOIN " + schema_name + ".users u2 ON pm.id_To = u2.id "
            "WHERE (pm.id_From = ? AND pm.id_To = ?) "
            "   OR (pm.id_From = ? AND pm.id_To = ?) "
            "ORDER BY m.timeofMessage"
        ).bind(userId1, userId2, userId2, userId1).execute();

        for (mysqlx::Row row : result) {
            MessageRecord msg;
            msg.id            = row[0].get<int>();
            msg.from_user_id  = row[1].get<int>();
            msg.to_user_id    = row[2].get<int>();
            msg.from_username = row[3].get<std::string>();
            msg.to_username   = row[4].get<std::string>();
            msg.content       = row[5].get<std::string>();
            msg.timestamp     = row[6].get<std::string>();

            messages.push_back(std::move(msg));
        }

        std::cout << "Retrieved " << messages.size() << " messages between user " << userId1 << " and user " << userId2 << std::endl;

    } catch (const mysqlx::Error& err) {
        std::cerr << "getPrivateMessagesBetweenTwo error: " << err << std::endl;
    }
    return messages;
}


int DatabaseManager::getUserId(const std::string& username) const {
    if (!isConnected()) return 0;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql("SELECT id FROM " + schema_name + ".users WHERE username = ?").bind(username).execute();

        if (result.count() == 0) {
            return 0;
        }

        mysqlx::Row row = result.fetchOne();
        return row[0].get<int>();
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "Get user ID error: " << err << std::endl;
        return 0;
    }
}

std::string DatabaseManager::getGroupNameById(const int group_id) const {
    if (!isConnected()) return "";
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql("SELECT name_group FROM " + schema_name + ".groups1 WHERE id = ?").bind(group_id).execute();

        if (result.count() == 0) {
            return "";
        }

        mysqlx::Row row = result.fetchOne();
        return row[0].get<std::string>();
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "Get user ID error: " << err << std::endl;
        return "";
    }
}

int DatabaseManager::getGroupId(const std::string& group_name) const {
    if (!isConnected()) return 0;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql("SELECT id FROM " + schema_name + ".groups1 WHERE name_group = ?").bind(group_name).execute();

        if (result.count() == 0) {
            return 0;
        }

        mysqlx::Row row = result.fetchOne();
        return row[0].get<int>();
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "Get group ID error: " << err << std::endl;
        return 0;
    }
}

std::vector<std::string> DatabaseManager::getAllUsers() const {
    std::vector<std::string> users;
    if (!isConnected()) return users;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult result = sess->sql("SELECT username FROM " + schema_name + ".users ORDER BY username").execute();

        for (mysqlx::Row row : result) {
            users.push_back(row[0].get<std::string>());
        }
            
    } catch (const mysqlx::Error &err) {
        std::cerr << "Get all users error: " << err << std::endl;
    }

    return users;
}

std::vector<DatabaseManager::MessageRecord> DatabaseManager::getGroupMessages(const int group_id) const {
    std::vector<MessageRecord> messages;
    if (!isConnected()) return messages;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult res = sess->sql("SELECT "
            "m.id_of_msg, "
            "gm.sender_id, "
            "u.username, "
            "g.name_group, "
            "m.message, "
            "DATE_FORMAT(m.timeofMessage, '%d-%m-%Y %H:%i:%s') AS ts "
            "FROM " + schema_name + ".group_messages gm "
            "JOIN " + schema_name + ".messages m "
            "  ON gm.message_id = m.id_of_msg "
            "JOIN " + schema_name + ".users u "
            "  ON gm.sender_id = u.id "
            "JOIN " + schema_name + ".groups1 g "
            "  ON gm.group_id = g.id "
            "WHERE gm.group_id = ? "
            "ORDER BY m.timeofMessage").bind(group_id).execute();

        for (auto row : res) {
            MessageRecord msg;
            msg.id = row[0].get<int>();
            msg.from_user_id = row[1].get<int>();
            msg.from_username = row[2].get<std::string>();
            msg.to_username = row[3].get<std::string>();
            msg.content = row[4].get<std::string>();
            msg.timestamp = row[5].get<std::string>();
            messages.push_back(msg);
        }
    }
    catch (const mysqlx::Error& err) {
        std::cerr << "getGroupMessages error: " << err << '\n';
    }

    return messages;
}


std::vector<std::string> DatabaseManager::getPendingFriendRequests(const int userId) const {
    std::vector<std::string> requests;
    if (!isConnected()) return requests;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult res = sess->sql("SELECT u.username "
            "FROM " + schema_name + ".contacts c "
            "JOIN " + schema_name + ".users u ON c.userId1 = u.id "
            "WHERE c.userId2 = ? AND c.areTheyFriends = FALSE").bind(userId).execute();

        for (mysqlx::Row row : res) {
            requests.push_back(row[0].get<std::string>());
        }

    } catch (const mysqlx::Error& err) {
        std::cerr << "getPendingFriendReqs error: " << err << std::endl;
    }
    return requests;
}


bool DatabaseManager::acceptFriendRequests(const int fromUserId, const int toUserId) {
    if (!isConnected()) return false;
    std::lock_guard<std::recursive_mutex> lock(db_mutex);

    try {
        mysqlx::SqlResult res = sess->sql(
            "UPDATE " + schema_name + ".contacts SET areTheyFriends = TRUE "
            "WHERE userId1 = ? AND userId2 = ? AND areTheyFriends = FALSE").bind(fromUserId, toUserId).execute();

        return res.getAffectedItemsCount() > 0;
    } catch (const mysqlx::Error& err) {
        std::cerr << "acceptFriendRequests error: " << err << std::endl;
        return false;
    }
}