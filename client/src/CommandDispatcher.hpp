/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandDispatcher
*/

#pragma once

#include <map>
#include <vector>

#include "CommandParser.hpp"

namespace client {
class CommandDispatcher {
  public:
    explicit CommandDispatcher(SendFct sendFn);

    bool dispatch(const ParseResult& parsed, Context& ctx);

    void setUserUuid(const std::string& uuid) { _userUuid = uuid; }

  private:
    static bool _validateArgs(const CommandArgs& args,
                              std::size_t expectedCount,
                              const std::vector<std::size_t>& maxLengths,
                              const std::string& usage);

    static bool _hasTeam(const Context& ctx);
    static bool _hasChannel(const Context& ctx);
    static bool _hasThread(const Context& ctx);

    static mtp_header_t _makeHeader(CommandCode cmd, uint32_t payloadLen);

    static void _help(const CommandArgs&, Context&);
    void _login(const CommandArgs&, Context&) const;
    void _logout(const CommandArgs&, Context&) const;
    void _users(const CommandArgs&, Context&) const;
    void _user(const CommandArgs&, Context&) const;
    void _send(const CommandArgs&, Context&) const;
    void _messages(const CommandArgs&, Context&) const;
    void _subscribe(const CommandArgs&, Context&) const;
    void _subscribed(const CommandArgs&, Context&) const;
    void _unsubscribe(const CommandArgs&, Context&) const;
    static void _use(const CommandArgs&, Context&);
    void _create(const CommandArgs&, Context&) const;
    void _list(const CommandArgs&, Context&) const;
    void _info(const CommandArgs&, Context&) const;

    std::map<std::string, CommandHandler> _handlers;
    SendFct _sendFn;
    std::string _userUuid;
};
}  // namespace client
