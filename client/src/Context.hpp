/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Context
*/

#pragma once

#include <string>
#include <string_view>


namespace client {

inline constexpr std::string_view INITIAL_STATE = "None";
inline constexpr std::string_view ACTIVE_STATE = "Active";

struct Context {
    std::string team_uuid;
    std::string channel_uuid;
    std::string thread_uuid;
};
}  // namespace client
