#include "CommandHandler.hpp"
#include "NetworkClientManager/NetworkManager.hpp"
#include <nlohmann/json.hpp>

CommandHandler::CommandHandler(ClientNetworkManager& net) : network(net) {}

void CommandHandler::sendLogin(const std::string& username, const std::string& password) {
    nlohmann::json j;
    j["type"] = "login";
    j["username"] = username;
    j["password"] = password;
    network.sendMessage(network.getSocketFd(), j.dump());
}


void CommandHandler::sendRegister(const std::string& username, const std::string& password) {
    nlohmann::json j;
    j["type"] = "register";
    j["username"] = username;
    j["password"] = password;
    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::sendPrivateMessage(const std::string& to, const std::string& content) {
    nlohmann::json j;
    j["type"] = "message";
    j["to"] = to;
    j["content"] = content;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::createGroup(const std::string& group) {
    nlohmann::json j;
    j["type"] = "create_group";
    j["group"] = group;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::addUserToGroup(const std::string& group_name, const std::string& username) {
    nlohmann::json j;
    j["type"] = "add_to_group";
    j["group_name"] = group_name;
    j["username"] = username;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::requestHistory(const std::string& with_user) {
    nlohmann::json j;
    j["type"] = "get_history";
    j["with_user"] = with_user;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::openGroupChat(const std::string& group_name) {
    nlohmann::json j;
    j["type"] = "open_group_chat";
    j["group"] = group_name;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::sendGroupMessage(int group_id, const std::string& content) {
    nlohmann::json j;
    j["type"] = "group_message";
    j["group_id"] = group_id;
    j["content"] = content;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::addContact(const std::string& username) {
    nlohmann::json j;
    j["type"] = "add_contact";
    j["username"] = username;

    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::listFriendRequests() {
    nlohmann::json j;
    j["type"] = "list_friend_requests";
    network.sendMessage(network.getSocketFd(), j.dump());
}

void CommandHandler::acceptFriendRequest(const std::string& username) {
    nlohmann::json j;
    j["type"] = "accept_friend_request";
    j["username"] = username;
    network.sendMessage(network.getSocketFd(), j.dump());
}