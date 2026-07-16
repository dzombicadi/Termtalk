#pragma once

#include "DatabaseManager/DatabaseManager.hpp"
#include <string>
#include <vector>

class ServerNetworkManager;

class MessageService {
private:
    DatabaseManager& db_manager;
    ServerNetworkManager& network_manager;

public:
    MessageService(ServerNetworkManager& server_net_manager, DatabaseManager& db_manag);
    bool sendMessage(const std::string& from_username, const std::string& to_username, const std::string& content);
    std::vector<DatabaseManager::MessageRecord> getChatHistory(const std::string& username1, const std::string& username2) const;
    std::vector<std::string> getContacts(const std::string& username) const;

    std::vector<DatabaseManager::MessageRecord> getGroupChatHistory(const std::string& username1, const std::string& username2) const;
    bool sendGroupMessage(const std::string& from_username, const std::string& to_group_name, const std::string& content);

    bool addUsersAsContacts(const std::string& username_from, const std::string& username_to);
};
