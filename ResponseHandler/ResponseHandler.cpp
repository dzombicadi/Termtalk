#include "ResponseHandler.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

// j.value - set's default value for specified field

void ResponseHandler::handle(const nlohmann::json& j) {
    const std::string type = j.value("type", "");

    if (type == "login_response" || type == "register_response") {
        if (j.value("success", false))
            std::cout << j.value("message", "");
    }

    else if (type == "message_ack") {
        std::cout << j.value("message", "") << std::endl;
    }

    else if (type == "createGroup_response") {
        std::cout << j.value("message", "") << std::endl;
    }

    else if (type == "group_message_ack") {
        std::cout << j.value("message", "") << std::endl;
    }

    else if (type == "history_response") {
        std::cout << std::endl << "--- Chat history ---" << std::endl;
        for (const auto& m : j["messages"]) {
            std::cout << "[" << m.value("timestamp", "") << "] " << m.value("from", "") << ": " << m.value("content", "") << std::endl;
        }
    }

    else if (type == "group_history_response") {
        current_group_id = j.value("group_id", -1);

        std::cout << "Group: " << j.value("group", "") << std::endl;

        for (const auto& m : j["messages"]) {
            std::cout << "[" << m.value("timestamp", "") << "] " << m.value("from", "") << ": " << m.value("content", "") << std::endl;
        }
    }

    else if (type == "group_history_response" || type == "add_to_group_response" || type == "group_message") {
        std::cout << j.value("message", "") << std::endl;
    }

    else if(type == "sending_contact_to_user") {
        std::cout << j.value("message", "") << std::endl;
    }

    
    else if (type == "friend_requests") {
    auto reqs = j["requests"];

    if (reqs.empty()) {
        std::cout << "No pending friend requests.\n";
    } else {
        std::cout << std::endl << "--- Friend Requests ---" << std::endl;
        for (const auto& u : reqs) {
            std::cout << "- " << u.get<std::string>() << std::endl;
            }
        }
    }

    else if (type == "accept_friend_response") {
        std::cout << j.value("message", "") << std::endl;
    }

    else {
        std::cout << "[Unknown response]" << std::endl << j.dump(4) << std::endl;
    }
}

int ResponseHandler::getCurrentGroupId() const {
    return current_group_id;
}