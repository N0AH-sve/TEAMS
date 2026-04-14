#pragma once

#include <ctime>
#include <string>

struct Reply {
    std::string uuid;
    std::string thread_uuid;
    std::string user_uuid;
    std::string body;
    time_t timestamp;
};
