#pragma once

#include <string>

#include "Team.hpp"

struct User {
    std::string uuid;
    std::string name;

    std::vector<std::string> team_uuids;
};
