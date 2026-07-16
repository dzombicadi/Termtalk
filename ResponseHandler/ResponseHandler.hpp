#pragma once
#include <nlohmann/json_fwd.hpp>

class ResponseHandler {
private:
    int current_group_id = -1;
public:
    void handle(const nlohmann::json& response);
    int getCurrentGroupId() const;
};
