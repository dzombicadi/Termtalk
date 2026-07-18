#pragma once

#include <map>
#include <string>
#include <mutex>
#include <nlohmann/json_fwd.hpp>
#include "Network.hpp"   // socket_t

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

    std::map<socket_t, std::string> logged_users;
    std::mutex users_mutex;

    std::string getLoggedUser(socket_t client_fd);

public:
    RequestHandler(ServerNetworkManager& network_manag, UserService& usr_srv, MessageService& msg_srv, DatabaseManager& db_man);

    void sendResponse(socket_t client_fd, const nlohmann::json& response);
    void sendError(socket_t client_fd, const std::string& err_message);
    void handleClient(socket_t client_fd);
    void handleLogin(socket_t client_fd, const nlohmann::json& request);
    void handleRegister(socket_t client_fd, const nlohmann::json& request);
    void handleMessage(socket_t client_fd, const nlohmann::json& request);
    void handleGetHistory(socket_t client_fd, const nlohmann::json& request);
    void processRequest(socket_t client_fd, const nlohmann::json& req);

    void handleOpenGroupChat(socket_t client_fd, const nlohmann::json& req);
    void handleCreateGroup(socket_t client_fd, const nlohmann::json& request);
    void handleAddToGroup(socket_t client_fd, const nlohmann::json& request);
    void handleGroupMessage(socket_t client_fd, const nlohmann::json& request);


    void handleAddContact(socket_t client_fd, const nlohmann::json& request);
    void handleListFriendRequests(const socket_t client_fd);
    void handleAcceptFriendRequest(const socket_t client_fd, const nlohmann::json& req);
};
