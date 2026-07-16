#include "MessageService/MessageService.hpp"
#include "NetworkClientManager/NetworkManager.hpp"

#include <iostream>

MessageService::MessageService(ServerNetworkManager& server_net_manager, DatabaseManager& db_manag) : db_manager(db_manag), network_manager(server_net_manager) {}

bool MessageService::sendMessage(const std::string& from_username, const std::string& to_username, const std::string& content) {
    if (!db_manager.isConnected()) return false;

    const int from_user_id = db_manager.getUserId(from_username);
    const int to_user_id   = db_manager.getUserId(to_username);

    if (from_user_id == -1 || to_user_id == -1) {
        std::cerr << "User not found." << std::endl;
        return false;
    }

    const int message_id = db_manager.insertPrivateMessage(from_user_id, to_user_id, content);

    if (message_id == -1) {
        std::cerr << "Failed to insert private message." << std::endl;
        return false;
    }

    std::cout << "Message sent successfully!" << std::endl;
    return true;
}

std::vector<DatabaseManager::MessageRecord> MessageService::getChatHistory(const std::string& username1, const std::string& username2) const {
    std::vector<DatabaseManager::MessageRecord> chat_history;
    if (!db_manager.isConnected()) return chat_history;

    const int user1 = db_manager.getUserId(username1);
    const int user2 = db_manager.getUserId(username2);

    if (user1 == -1 || user2 == -1) {
        std::cerr << "User not found." << std::endl;
        return chat_history;
    }

    return db_manager.getPrivateMessagesBetweenTwo(user1, user2);
}

std::vector<DatabaseManager::MessageRecord> MessageService::getGroupChatHistory(const std::string& username1, const std::string& username2) const {
    std::vector<DatabaseManager::MessageRecord> chat_history;
    if (!db_manager.isConnected()) return chat_history;

    const int user1 = db_manager.getUserId(username1);
    const int user2 = db_manager.getUserId(username2);

    if (user1 == -1 || user2 == -1) {
        std::cerr << "User not found." << std::endl;
        return chat_history;
    }

    return db_manager.getPrivateMessagesBetweenTwo(user1, user2);
}

std::vector<std::string> MessageService::getContacts(const std::string& username) const {
    std::vector<std::string> contacts;
    if (!db_manager.isConnected()) return contacts;

    const int user_id = db_manager.getUserId(username);
    if (user_id == -1) return contacts;

    return db_manager.getUserFriends(user_id);
}

bool MessageService::sendGroupMessage(const std::string& from_username, const std::string& to_group_name, const std::string& content) {
    if (!db_manager.isConnected()) return false;

    const int from_user_id = db_manager.getUserId(from_username);
    const int group_id = db_manager.getGroupId(to_group_name);

    const int message_id = db_manager.insertGroupMessage(group_id, from_user_id, content);

    if (message_id == -1) {
        std::cerr << "Failed to insert private message." << std::endl;
        return false;
    }

    std::cout << "Message sent successfully!" << std::endl;
    return true;
}