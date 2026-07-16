#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <mysqlx/xdevapi.h>

class DatabaseManager {
public:
    struct MessageRecord {
        int id;
        int from_user_id;
        int to_user_id;
        std::string from_username;
        std::string to_username;
        std::string content;
        std::string timestamp;
    };

private:
    mysqlx::Session* sess;
    std::string schema_name;

    // one session shared by all client threads -> serialize access
    // (recursive: addContactFriends calls areContactFriends while holding the lock)
    mutable std::recursive_mutex db_mutex;

public:
    explicit DatabaseManager(const std::string& db_url, const std::string& schema = "baza_Adi");

    ~DatabaseManager();

    bool isConnected() const noexcept;

    bool insertUser(const std::string& username, const std::string& pass);
    bool userExists(const std::string& username) const;
    bool validateUser(const std::string& username, const std::string& pass) const;

    bool areContactFriends(const int userId1, const int userId2) const;
    bool addContactFriends(const int userId1, const int userId2);

    int getUserId(const std::string& username) const;
    int getGroupId(const std::string& group_name) const;

    std::vector<std::string> getUserFriends(const int userId);
    int insertPrivateMessage(int from_user_id, int to_user_id, const std::string& message);

    MessageRecord getMessageById(const int id_of_msg) const;
    std::vector<MessageRecord> getPrivateMessagesBetweenTwo(const int userId1, const int userId2) const;
    std::vector<std::string> getAllUsers() const;


    int createGroup(const std::string& group_name, const int creator_user_id);
    bool addUserToGroup(int group_id, int user_id);
    bool isUserInGroup(int group_id, int user_id);
    int insertGroupMessage(int group_id, int sender_id, const std::string& content);

    std::vector<DatabaseManager::MessageRecord> getGroupMessages(const int group_id) const;
    std::string getGroupNameById(const int group_id) const;

    std::vector<std::string> getPendingFriendRequests(const int userId) const;
    bool acceptFriendRequests(const int fromUserId, const int toUserId);
};
