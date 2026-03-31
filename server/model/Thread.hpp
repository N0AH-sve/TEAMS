#pragma once

#include <ctime>
#include <string>
#include <vector>

struct Thread {
    std::string uuid;
    std::string channel_uuid;
    std::string creator_uuid;
    std::string title;
    std::string body;
    time_t timestamp;

    std::vector<std::string> reply_ids;
};
