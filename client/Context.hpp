#pragma once

#include <string>


namespace client {

inline constexpr std::string_view INITIAL_STATE = "None";

struct Context {
    std::string team_uuid;
    std::string channel_uuid;
    std::string thread_uuid;
};
}  // namespace client
