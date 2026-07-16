#pragma once
#include <string>

class ClientNetworkManager;

class CommandHandler {
public:
    CommandHandler(ClientNetworkManager& net);


    void sendLogin(const std::string& username, const std::string& password);
    void sendRegister(const std::string& username, const std::string& password);

    void sendPrivateMessage(const std::string& to, const std::string& content);
    void createGroup(const std::string& group);
    void addUserToGroup(const std::string& group_name, const std::string& username);
    void requestHistory(const std::string& with_user);

    void openGroupChat(const std::string& group_name);
    void sendGroupMessage(int group_id, const std::string& content);

    void addContact(const std::string& username);
    void listFriendRequests();
    void acceptFriendRequest(const std::string& username);

private:
    ClientNetworkManager& network;
    
};