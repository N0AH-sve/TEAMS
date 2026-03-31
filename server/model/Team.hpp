#pragma once

#include <string>
#include <vector>

struct Team {
    std::string uuid;
    std::string name;
    std::string description;

    std::vector<std::string> user_uuids;
    std::vector<std::string> channel_uuids;
};
