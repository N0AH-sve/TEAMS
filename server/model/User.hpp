#pragma once

#include <string>

#include "Team.hpp"

struct User {
    std::string uuid;
    std::string name;
    bool is_connected = false;

    std::vector<std::string> team_uuids;
};
