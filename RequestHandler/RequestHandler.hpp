#pragma once

#include <map>
#include <string>
#include <mutex>
#include <nlohmann/json_fwd.hpp>

class ServerNetworkManager;
class UserService;
class MessageService;
class DatabaseManager;


class RequestHandler {
private:
    ServerNetworkManager& network_manager;
    UserService& usr_service;
    MessageService& msg_service;
    DatabaseManager& db_manager;

    std::map<int, std::string> logged_users;
    std::mutex users_mutex;

    std::string getLoggedUser(int client_fd);

public:
    RequestHandler(ServerNetworkManager& network_manag, UserService& usr_srv, MessageService& msg_srv, DatabaseManager& db_man);

    void sendResponse(int client_fd, const nlohmann::json& response);
    void sendError(int client_fd, const std::string& err_message);
    void handleClient(int client_fd);
    void handleLogin(int client_fd, const nlohmann::json& request);
    void handleRegister(int client_fd, const nlohmann::json& request);
    void handleMessage(int client_fd, const nlohmann::json& request);
    void handleGetHistory(int client_fd, const nlohmann::json& request);
    void processRequest(int client_fd, const nlohmann::json& req);

    void handleOpenGroupChat(int client_fd, const nlohmann::json& req);
    void handleCreateGroup(int client_fd, const nlohmann::json& request);
    void handleAddToGroup(int client_fd, const nlohmann::json& request);
    void handleGroupMessage(int client_fd, const nlohmann::json& request);


    void handleAddContact(int client_fd, const nlohmann::json& request);
    void handleListFriendRequests(const int client_fd);
    void handleAcceptFriendRequest(const int client_fd, const nlohmann::json& req);
};
