#pragma once
#include <string>

class DatabaseManager;

class UserService {
private:
    DatabaseManager& db_manager;

public:
    explicit UserService(DatabaseManager& db_manag);

    bool loginUser(const std::string& username, const std::string& password);
    bool registerUser(const std::string& username, const std::string& password);
    bool userExists(const std::string& username) const;

    int createGroup(const std::string& group_name, const int& creator_user_id) const;

    bool addUsersAsContacts(const std::string& username_from, const std::string& username_to);
};
