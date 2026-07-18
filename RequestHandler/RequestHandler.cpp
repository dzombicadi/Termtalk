#include "RequestHandler.hpp"

#include "NetworkClientManager/NetworkManager.hpp"
#include "UserService/UserService.hpp"
#include "MessageService/MessageService.hpp"
#include "DatabaseManager/DatabaseManager.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

RequestHandler::RequestHandler(ServerNetworkManager& network_manag, UserService& usr_srv, MessageService& msg_srv, DatabaseManager& db_man)
    : network_manager(network_manag), usr_service(usr_srv), msg_service(msg_srv), db_manager(db_man) {}

// Returns the username for this connection, or "" if not logged in (thread-safe)
std::string RequestHandler::getLoggedUser(socket_t client_fd) {
    std::lock_guard<std::mutex> lock(users_mutex);
    auto it = logged_users.find(client_fd);
    return it == logged_users.end() ? std::string{} : it->second;
}

// https://json.nlohmann.me/api/basic_json/dump/
void RequestHandler::sendResponse(socket_t client_fd, const nlohmann::json& response) {
    std::string json_string = response.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    network_manager.sendMessage(client_fd, json_string);
}


void RequestHandler::sendError(socket_t client_fd, const std::string& error_message) {
    nlohmann::json error;
    error["type"] = "error";
    error["message"] = error_message;
    sendResponse(client_fd, error);
}


void RequestHandler::processRequest(socket_t client_fd, const nlohmann::json& req) {
    if (!req.contains("type")) {
        sendError(client_fd, "Missing 'type' field");
        return;
    }

    std::string type = req["type"];

    if (type == "login") {
        handleLogin(client_fd, req);
    } else if (type == "register") {
        handleRegister(client_fd, req);
    } else if (type == "message") {
        handleMessage(client_fd, req);
    } else if (type == "get_history") {
        handleGetHistory(client_fd, req);
    } else if (type == "open_group_chat") {
        handleOpenGroupChat(client_fd, req);
    } else if (type == "group_message") {
        handleGroupMessage(client_fd, req);
    } else if (type == "create_group") {
        handleCreateGroup(client_fd, req);
    } else if (type == "add_to_group") {
        handleAddToGroup(client_fd, req);
    } else if (type == "add_contact") {
        handleAddContact(client_fd, req);
    } else if (type == "list_friend_requests") {
        handleListFriendRequests(client_fd);
    } else if (type == "accept_friend_request") {
        handleAcceptFriendRequest(client_fd, req);
    } else {
        sendError(client_fd, "Unknown request type: " + type);
    }
}

void RequestHandler::handleGroupMessage(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("type") || !request.contains("group_id") || !request.contains("content")) {
        sendError(client_fd, "Missing group id or type or content");
        return;
    }

    std::string from_username = getLoggedUser(client_fd);
    if (from_username.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    const int group_id = request["group_id"];
    std::string content = request["content"];

    const int user_id = db_manager.getUserId(from_username);
    if (!db_manager.isUserInGroup(group_id, user_id)) {
        sendError(client_fd, "You are not in this group");
        return;
    }

    std::cout << "Message sent to group " << group_id << std::endl;
    bool success = msg_service.sendGroupMessage(from_username, group_id, content);
        
    nlohmann::json response;
    response["type"] = "group_message";
    response["success"] = success;

    if (success) {
        response["message"] = "Message sent";
    } else {
        response["message"] = "Failed to send message\n";
    }

    sendResponse(client_fd, response);
}

void RequestHandler::handleOpenGroupChat(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("group")) {
        sendError(client_fd, "Missing group name");
        return;
    }

    std::string username = getLoggedUser(client_fd);
    if (username.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    std::string group_name = request["group"];
    int user_id = db_manager.getUserId(username);

    int group_id = db_manager.getGroupId(group_name);
    if (group_id == 0) {
        std::string err = "Group does not exist";
        sendError(client_fd, err);
        return;
    }

    if (!db_manager.isUserInGroup(group_id, user_id)) {
        std::string err = "You are not in this group";
        sendError(client_fd, err);
        return;
    }

    auto history = db_manager.getGroupMessages(group_id);

    nlohmann::json res;
    res["type"] = "group_history_response";
    res["group"] = group_name;
    res["group_id"] = group_id;
    res["messages"] = nlohmann::json::array();

    for (const auto& msg : history) {
        res["messages"].push_back({ {"from", msg.from_username}, {"content", msg.content}, {"timestamp", msg.timestamp} });
    }

    sendResponse(client_fd, res);
}

void RequestHandler::handleCreateGroup(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("type") || !request.contains("group")) {
        sendError(client_fd, "Missing type or group name!");
        return;
    }

    std::string group_name = request["group"];

    std::cout << "[Making group name] Attempting to make group: " << group_name << std::endl;

    std::string creator_username = getLoggedUser(client_fd);
    if (creator_username.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    const int creator_user_id = db_manager.getUserId(creator_username);
        
    const int group_id = usr_service.createGroup(group_name, creator_user_id);
        
    nlohmann::json response;
    response["type"] = "createGroup_response";

    if (group_id != 0) {
        response["message"] = "Group created successfully.";
        response["group_id"] = group_id;
        response["group"] = group_name;
        response["success"] = true;
    } else {
        response["message"] = "Invalid group name.";
        response["success"] = false;
    }

    sendResponse(client_fd, response);
}

void RequestHandler::handleAddToGroup(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("group_name") || !request.contains("username") || !request.contains("type")) {
        sendError(client_fd, "Missing some parameter in adding user to the group.");
        return;
    }

    std::string requester_username = getLoggedUser(client_fd);
    if (requester_username.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    int group_id = db_manager.getGroupId(request["group_name"]);
    std::string target_username = request["username"];

    int requester_id = db_manager.getUserId(requester_username);
    int target_user_id = db_manager.getUserId(target_username);

    nlohmann::json response;

    if(!db_manager.areContactFriends(requester_id, target_user_id)) {
        response["type"] = "add_to_group_response";
        response["success"] = false;
        response["username"] = target_username;
        response["group_id"] = group_id;
        response["message"] = "You are not friends with " + target_username;
        sendResponse(client_fd, response);
        return;
    }

    if (target_user_id == 0) {
        sendError(client_fd, "User does not exist");
        return;
    }

    if (!db_manager.isUserInGroup(group_id, requester_id)) {
        sendError(client_fd, "You are not a member of this group");
        return;
    }

    if (db_manager.isUserInGroup(group_id, target_user_id)) {
        sendError(client_fd, "User is already in the group");
        return;
    }

    if (!db_manager.addUserToGroup(group_id, target_user_id)) {
        sendError(client_fd, "Failed to add user to group");
        return;
    }

    response["type"] = "add_to_group_response";
    response["success"] = true;
    response["group_id"] = group_id;
    response["username"] = target_username;

    sendResponse(client_fd, response);
}


void RequestHandler::handleClient(socket_t client_fd) {
    std::cout << "Starting handler for a client with client fd: " << client_fd << std::endl;

    while(network_manager.getRunning()) {
        std::string json_string;

        if(!network_manager.receiveMessage(client_fd, json_string)) {
            std::cout << "Client with client fd: " << client_fd << " disconnected." << std::endl;

            {
                std::lock_guard<std::mutex> lock(users_mutex);
                logged_users.erase(client_fd);
            }
            break;
        }

        try {
            nlohmann::json request = nlohmann::json::parse(json_string);
            processRequest(client_fd, request);
        } catch (nlohmann::json::exception &e) {
            std::cerr << e.what() << std::endl;
            sendError(client_fd, "Invalid request format");
        }
    }

    network_manager.closeConnection(client_fd);   
}

void RequestHandler::handleLogin(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("username") || !request.contains("password")) {
        sendError(client_fd, "Missing username or password");
        return;
    }

    const std::string username = request["username"];
    const std::string password = request["password"];

    std::cout << "[Login request] User attempting login: " << username << std::endl;

    const bool success = usr_service.loginUser(username, password);
        
    nlohmann::json response;
    response["type"] = "login_response";
    response["success"] = success;

    if (success) {
        response["message"] = "Login successful\n";
        response["username"] = username;
            
        {
            std::lock_guard<std::mutex> lock(users_mutex);
            logged_users[client_fd] = username;
        }
    } else {
        response["message"] = "Invalid username or password\n";
        response["username"] = username;
    }

    sendResponse(client_fd, response);
}

void RequestHandler::handleRegister(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("username") || !request.contains("password")) {
        sendError(client_fd, "Missing username or password");
        return;
    }

    std::string username = request["username"];
    std::string password = request["password"];

    std::cout << "[Register request] New user registration: " << username << std::endl;

    const bool success = usr_service.registerUser(username, password);
        
    nlohmann::json response;
    response["type"] = "register_response";
    response["success"] = success;

    if (success) {
        response["message"] = "Registration successful\n";
        response["username"] = username;
    } else {
        response["message"] = "Username already exists\n";
    }

    sendResponse(client_fd, response);
}

void RequestHandler::handleMessage(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("to") || !request.contains("content")) {
        sendError(client_fd, "Missing 'to' or 'content' field");
        return;
    }

    std::string to_user = request["to"];
    std::string content = request["content"];
        
    std::string from_user = getLoggedUser(client_fd);
    if (from_user.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }
    nlohmann::json response;

    if(!db_manager.areContactFriends(db_manager.getUserId(to_user), db_manager.getUserId(from_user))) {
        response["type"] = "message_ack";
        response["success"] = false;
        response["message"] = "You are not friends with " + to_user;
        sendResponse(client_fd, response);
        return;
    }

    std::cout << "From " << from_user << " to " << to_user  << ": " << content << std::endl;
    bool success = msg_service.sendMessage(from_user, to_user, content);
    response["type"] = "message_ack";
    response["success"] = success;

    if (success) {
        response["message"] = "Message sent";
    } else {
        response["message"] = "Failed to send message";
    }

    sendResponse(client_fd, response);
}


void RequestHandler::handleGetHistory(socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("with_user")) {
        sendError(client_fd, "Missing 'with_user' field");
        return;
    }

    std::string with_user = request["with_user"];

    // Check logged-in user
    std::string current_user = getLoggedUser(client_fd);
    if (current_user.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    // check if user exists
    int target_user_id = db_manager.getUserId(with_user);
    if (target_user_id == 0) {
        sendError(client_fd, "User '" + with_user + "' does not exist");
        return;
    }

    // now safe to fetch history
    auto history = msg_service.getChatHistory(current_user, with_user);

    nlohmann::json response;
    response["type"] = "history_response";
    response["with_user"] = with_user;
    response["messages"] = nlohmann::json::array();

    for (const auto& msg : history) {
        nlohmann::json msg_json;
        msg_json["from"] = msg.from_username;
        msg_json["to"] = msg.to_username;
        msg_json["content"] = msg.content;
        msg_json["timestamp"] = msg.timestamp;
        response["messages"].push_back(msg_json);
    }

    response["count"] = history.size();

    sendResponse(client_fd, response);
}


void RequestHandler::handleAddContact(const socket_t client_fd, const nlohmann::json& request) {
    if (!request.contains("username")) {
        sendError(client_fd, "Missing username field to add as contact");
        return;
    }

    std::string username_to_addContact = request["username"];
        
    std::string from_user = getLoggedUser(client_fd);
    if (from_user.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    std::cout << "Username " << from_user << " is trying to add user " << username_to_addContact << " as contact." << std::endl;
    bool success = usr_service.addUsersAsContacts(from_user, username_to_addContact);

    nlohmann::json response;
    response["type"] = "sending_contact_to_user";
    response["success"] = success;

    if (success) {
        response["message"] = "Contact to user sent successfuly.\n";
    } else {
        response["message"] = "Failed to send contact request\n";
    }

    sendResponse(client_fd, response);
}

void RequestHandler::handleListFriendRequests(const socket_t client_fd) {
    std::string username = getLoggedUser(client_fd);
    if (username.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    const int userId = db_manager.getUserId(username);
    auto requests = db_manager.getPendingFriendRequests(userId);

    nlohmann::json res;
    res["type"] = "friend_requests";
    res["requests"] = requests;

    sendResponse(client_fd, res);
}

void RequestHandler::handleAcceptFriendRequest(socket_t client_fd, const nlohmann::json& req) {
    std::string username = getLoggedUser(client_fd);
    if (username.empty()) {
        sendError(client_fd, "You must login first");
        return;
    }

    if (!req.contains("username")) {
        sendError(client_fd, "Missing username field to accept a friend request");
        return;
    }

    const int toUserId = db_manager.getUserId(username);
    const int fromUserId = db_manager.getUserId(req["username"]);

    if(fromUserId == 0) {
        sendError(client_fd, "User that sent friend request no longer exists.");
        return;
    }

    const bool success = db_manager.acceptFriendRequests(fromUserId, toUserId);
    
    nlohmann::json res;
    res["type"] = "accept_friend_response";
    res["success"] = success;
    res["message"] = success ? "Friend request accepted" : "There is no such request";

    sendResponse(client_fd, res);
}