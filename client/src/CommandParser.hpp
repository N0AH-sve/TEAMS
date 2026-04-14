/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler
*/

#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "Context.hpp"
#include "Protocol.hpp"

namespace client {

struct ParseResult {
    bool ok = false;
    std::string error = {};
    std::string command = {};
    std::vector<std::string> args = {};
};

class CommandParser {
  public:
    static ParseResult parse(const std::string& line);

  private:
    static std::optional<std::string> extractQuoted(const std::string& line,
                                                    std::size_t& pos);
};

using CommandArgs = std::vector<std::string>;
using SendFct = std::function<void(const mtp_header_t&, const void*)>;
using CommandHandler = std::function<void(const CommandArgs&, Context&)>;


}  // namespace client
