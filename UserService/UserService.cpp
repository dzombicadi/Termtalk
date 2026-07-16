#include "UserService.hpp"
#include "DatabaseManager/DatabaseManager.hpp"
#include <iostream>

UserService::UserService(DatabaseManager& db_manag) : db_manager(db_manag) {}

bool UserService::loginUser(const std::string& username, const std::string& password) {
    if (!db_manager.isConnected()) return false;

    const bool is_logged = db_manager.validateUser(username, password);

    if (is_logged)
        std::cout << "User with username: " << username << " is logged in!\n";
    else
        std::cout << "User with username: " << username << " is NOT logged in!\n";

    return is_logged;
}

bool UserService::registerUser(const std::string& username, const std::string& password) {
    if (!db_manager.isConnected()) return false;

    if (db_manager.userExists(username)) {
        std::cout << "User with this username already exists.\n";
        return false;
    }

    const bool is_registered = db_manager.insertUser(username, password);

    if (is_registered)
        std::cout << "User with username: " << username << " is registered!\n";
    else
        std::cout << "User registration failed.\n";

    return is_registered;
}

bool UserService::userExists(const std::string& username) const {
    if (!db_manager.isConnected()) return false;

    if (db_manager.userExists(username)) {
        std::cout << "User with name " + username + " exists." << std::endl;
        return true;
    } else {
        std::cout << "User with name " + username + " does not exists." << std::endl;
        return false;
    }
}

int UserService::createGroup(const std::string& group_name, const int& creator_user_id) const {
    if (!db_manager.isConnected()) return 0;

    const int group_id = db_manager.createGroup(group_name, creator_user_id);

    if (group_id != 0) {
        std::cout << "Group with name " + group_name + " created." << std::endl;
    } else {
        std::cout << "Group with name " + group_name + " is not created." << std::endl;
    }

    return group_id;
}

bool UserService::addUsersAsContacts(const std::string& username_from, const std::string& username_to) {
    if (!db_manager.isConnected()) return false;

    const int from_user_id = db_manager.getUserId(username_from);
    const int to_username_id = db_manager.getUserId(username_to);

    if (to_username_id == 0) {
        std::cerr << "User does not exist" << std::endl;
        return false;
    }

    const bool success = db_manager.addContactFriends(from_user_id, to_username_id);

    if(success) {
        std::cout << "Contact is sent by " << username_from << " and user " << username_to << " has to accept it!" << std::endl;
        return true;
    } else {
        return false;
    }
}



