#pragma once

#include <string>
#include <vector>

struct Channel {
    std::string uuid;
    std::string team_uuid;
    std::string name;
    std::string description;

    std::vector<std::string> thread_uuids;
};
