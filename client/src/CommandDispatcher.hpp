/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandDispatcher
*/

#pragma once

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

    bool _hasTeam(const Context& ctx) const;
    bool _hasChannel(const Context& ctx) const;
    bool _hasThread(const Context& ctx) const;

    mtp_header_t _makeHeader(CommandCode cmd, uint32_t payloadLen) const;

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
    SendFct _sendFn;
    std::string _userUuid;
};
}  // namespace client
