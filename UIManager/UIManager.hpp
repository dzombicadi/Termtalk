#pragma once

#include <string>

class ClientNetworkManager;
class CommandHandler;
class ResponseHandler;

class UIManager {
public:
    UIManager(ClientNetworkManager& net, CommandHandler& cmd, ResponseHandler& resp);
    void start();

private:
    ClientNetworkManager& network;
    CommandHandler& command;
    ResponseHandler& response;

    bool logged_in = false;
    std::string current_user;

    // pre-login
    void login();
    void registerUser();

    // post-login
    void postLoginMenu();
    void openChat(const std::string& user);
    void createGroup();
    void addUser();
    void openGroupChat(const std::string& group_name);

    void addContact();
    void listFriendReqs();
};
