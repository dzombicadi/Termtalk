#include "UIManager.hpp"

#include "NetworkClientManager/NetworkManager.hpp"
#include "CommandHandler/CommandHandler.hpp"
#include "ResponseHandler/ResponseHandler.hpp"

#include <nlohmann/json.hpp>
#include <iostream>

UIManager::UIManager(ClientNetworkManager& net, CommandHandler& cmd, ResponseHandler& resp) : network(net), command(cmd), response(resp) {}

bool first_run = true;


void UIManager::start() {
    while (true) {
        std::cout << std::endl;
        std::cout << "1. Login" << std::endl;
        std::cout << "2. Register" << std::endl;
        std::cout << "3. Exit" << std::endl;
        std::cout << "Choice: ";
        std::string c;
        std::getline(std::cin, c);

        if (c == "1") login();
        else if (c == "2") registerUser();
        else if (c == "3") break;
        else std::cout << "Invalid option\n";
    }
}

void UIManager::login() {
    std::string user, pass;

    std::cout << "Username: ";
    std::getline(std::cin, user);
    std::cout << "Password: ";
    std::getline(std::cin, pass);

    command.sendLogin(user, pass);

    std::string raw;
    if (!network.receiveMessage(network.getSocketFd(), raw) || raw.empty()) {
        std::cerr << "Server disconnected during login." << std::endl;
        return;
    }

    nlohmann::json j = nlohmann::json::parse(raw);
    response.handle(j);

    if (j.value("success", false)) {
        logged_in = true;
        current_user = j.value("username", user);
        postLoginMenu();
    } else {
        std::cout << "Wrong username or password." << std::endl;
    }
}

void UIManager::registerUser() {
    std::string user, pass;

    std::cout << "Username: ";
    std::getline(std::cin, user);
    std::cout << "Password: ";
    std::getline(std::cin, pass);

    command.sendRegister(user, pass);

    std::string raw;
    if (!network.receiveMessage(network.getSocketFd(), raw) || raw.empty()) {
        std::cerr << "Server disconnected during registration." << std::endl;
        return;
    }

    response.handle(nlohmann::json::parse(raw));
}


void UIManager::postLoginMenu() {
    while (logged_in) {
        if(first_run) {
            std::cout << std::endl << "--- Logged in as " << current_user << " ---" << std::endl;
            first_run = false;
        }
        std::cout << "1. Open chat" << std::endl;
        std::cout << "2. Open group chat" << std::endl;
        std::cout << "3. Create group" << std::endl;
        std::cout << "4. Add user to group" << std::endl;
        std::cout << "5. Add a friend" << std::endl;
        std::cout << "6. List friend requests" << std::endl;
        std::cout << "7. Logout" << std::endl;
        std::cout << "Choice: ";

        std::string c;
        std::getline(std::cin, c);

        if (c == "1") {
            std::string user;
            std::cout << "Chat with: ";
            std::getline(std::cin, user);
            openChat(user);
        }
        else if (c == "2") {
            std::string group_name;
            std::cout << "Enter the name of the group chat: ";
            std::getline(std::cin, group_name);
            openGroupChat(group_name);
        }
        else if (c == "3") createGroup();
        else if (c == "4") addUser();
        else if (c == "5") addContact();
        else if (c == "6") listFriendReqs();
        else if (c == "7") {
            logged_in = false;
            current_user.clear();
            std::cout << "Logged out." << std::endl;
        }
        else {
            std::cout << "Invalid option" << std::endl;
        }
    }
}

void UIManager::openChat(const std::string& user) {
    while (true) {
        command.requestHistory(user);

        std::string raw;
        if (!network.receiveMessage(network.getSocketFd(), raw)) {
            std::cerr << "Server disconnected while fetching history.\n";
            logged_in = false;
            return;
        }

        if (raw.empty()) {
            std::cout << "No chat history." << std::endl;
            return;
        }

        nlohmann::json res;
        try {
            res = nlohmann::json::parse(raw);
        } catch (...) {
            std::cerr << "Invalid JSON from server." << std::endl;
            return;
        }

        if (res["type"] == "error") {
            std::cout << res["message"] << std::endl;
            return;
        }

        try {
            response.handle(res);
        } catch (...) {
            std::cerr << "Invalid history response from server." << std::endl;
            return;
        }

        std::cout << "(type /exit to leave chat)" << std::endl;

        std::string msg;
        std::cout << "> ";
        std::getline(std::cin, msg);

        if (msg == "/exit") break;
        if (msg.empty()) continue;

        command.sendPrivateMessage(user, msg);

        if (!network.receiveMessage(network.getSocketFd(), raw)) {
            std::cerr << "Server disconnected." << std::endl;
            logged_in = false;
            return;
        }

        if (!raw.empty()) {
            try {
                response.handle(nlohmann::json::parse(raw));
            } catch (...) {
                std::cerr << "Invalid message response from server." << std::endl;
            }
        }
    }
}


void UIManager::openGroupChat(const std::string& group_name) {
    while(true) {
        command.openGroupChat(group_name);

        std::string raw;
        if (!network.receiveMessage(network.getSocketFd(), raw)) {
            std::cerr << "Server disconnected while fetching group history." << std::endl;
            logged_in = false;
            return;
        }

        if (raw.empty()) {
            std::cout << "No group history." << std::endl;
            return;
        }

        nlohmann::json res;
        try {
            res = nlohmann::json::parse(raw);
        } catch (...) {
            std::cerr << "Invalid JSON from server." << std::endl;
            return;
        }

        if (res["type"] == "error") {
            std::cout << res["message"] << std::endl;
            return;
        }

        try {
            response.handle(res);
        } catch (...) {
            std::cerr << "Invalid group history response." << std::endl;
            return;
        }

        int group_id = response.getCurrentGroupId();

        std::cout << "(type /exit to leave group chat)" << std::endl;

        
        std::string msg;
        std::cout << "> ";
        std::getline(std::cin, msg);

        if (msg == "/exit") break;
        if (msg.empty()) continue;

        command.sendGroupMessage(group_id, msg);

        if (!network.receiveMessage(network.getSocketFd(), raw)) {
            std::cerr << "Server disconnected." << std::endl;
            logged_in = false;
            return;
        }

        if (!raw.empty()) {
            try {
                response.handle(nlohmann::json::parse(raw));
            } catch (...) {
                std::cerr << "Invalid group message response from server." << std::endl;
            }
        }
    }
}

void UIManager::createGroup() {
    std::string group;

    std::cout << "New group name: ";
    std::getline(std::cin, group);

    command.createGroup(group);

    std::string raw;
    if (network.receiveMessage(network.getSocketFd(), raw) && !raw.empty()) {
        response.handle(nlohmann::json::parse(raw));
    }
}

void UIManager::addUser() {
    std::string group, user;

    std::cout << "Group name: ";
    std::getline(std::cin, group);
    std::cout << "Username to add: ";
    std::getline(std::cin, user);

    command.addUserToGroup(group, user);

    std::string raw;
    if (network.receiveMessage(network.getSocketFd(), raw) && !raw.empty()) {
        response.handle(nlohmann::json::parse(raw));
    }
}

void UIManager::addContact() {
    std::string user;

    std::cout << "Username of a friend you wanna send contact request to: ";
    std::getline(std::cin, user);

    command.addContact(user);

    std::string raw;
    if (network.receiveMessage(network.getSocketFd(), raw) && !raw.empty()) {
        response.handle(nlohmann::json::parse(raw));
    }
}

void UIManager::listFriendReqs() {
    command.listFriendRequests();

    std::string raw;
    if(!network.receiveMessage(network.getSocketFd(), raw)) {
        std::cerr << "Server disconnected." << std::endl;
        logged_in = false;
        return;
    }

    nlohmann::json res;
    try {
        res = nlohmann::json::parse(raw);
    } catch (...) {
        std::cerr << "Invalid JSON from server" << std::endl;
        return;
    }

    if (res["type"] == "error") {
        std::cout << res["message"] << "\n";
        return;
    }

    response.handle(res);

    if (res["requests"].empty()) return;

    std::cout << "Enter username to accept (or empty to cancel): ";
    std::string user;
    std::getline(std::cin, user);

    if (user.empty()) return;

    command.acceptFriendRequest(user);

    if (!network.receiveMessage(network.getSocketFd(), raw)) {
        std::cerr << "Server disconnected." << std::endl;
        logged_in = false;
        return;
    }

    response.handle(nlohmann::json::parse(raw));

}
