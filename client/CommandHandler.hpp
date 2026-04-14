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

namespace client {

inline constexpr std::size_t MAX_NAME_LENGTH = 32;
inline constexpr std::size_t MAX_DESCRIPTION_LENGTH = 255;
inline constexpr std::size_t MAX_BODY_LENGTH = 512;
inline constexpr std::size_t UUID_LENGTH = 36;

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
using CommandHandler = std::function<void(const CommandArgs&, Context&)>;
class CommandDispatcher {
  public:
    CommandDispatcher();

    bool dispatch(const ParseResult& parsed, Context& ctx);

  private:
    bool _validateArgs(const CommandArgs& args, std::size_t expectedCount,
                       const std::vector<std::size_t>& maxLengths,
                       const std::string& usage) const;

    bool _hasTeam(const Context& ctx) const;
    bool _hasChannel(const Context& ctx) const;
    bool _hasThread(const Context& ctx) const;

    void _help(const CommandArgs&, Context&);
    void _login(const CommandArgs&, Context&);
    void _logout(const CommandArgs&, Context&);
    void _users(const CommandArgs&, Context&);
    void _user(const CommandArgs&, Context&);
    void _send(const CommandArgs&, Context&);
    void _messages(const CommandArgs&, Context&);
    void _subscribe(const CommandArgs&, Context&);
    void _subscribed(const CommandArgs&, Context&);
    void _unsubscribe(const CommandArgs&, Context&);
    void _use(const CommandArgs&, Context&);

    void _create(const CommandArgs&, Context&);
    void _list(const CommandArgs&, Context&);
    void _info(const CommandArgs&, Context&);

    std::map<std::string, CommandHandler> _handlers;
};

}  // namespace client
