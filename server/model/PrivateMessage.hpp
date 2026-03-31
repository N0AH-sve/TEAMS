#pragma once

#include <ctime>
#include <string>

struct PrivateMessage {
    std::string sender_uuid;
    std::string receiver_uuid;
    std::string body;
    time_t timestamp;
};
