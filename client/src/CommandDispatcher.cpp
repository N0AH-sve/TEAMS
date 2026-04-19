/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandDispatcher
*/

#include "CommandDispatcher.hpp"

#include <cstring>
#include <iostream>

namespace client {

CommandDispatcher::CommandDispatcher(SendFct sendFn)
    : _sendFn(std::move(sendFn)) {
    _handlers["/help"] = [this](const CommandArgs& a, Context& c) {
        _help(a, c);
    };
    _handlers["/login"] = [this](const CommandArgs& a, Context& c) {
        _login(a, c);
    };
    _handlers["/logout"] = [this](const CommandArgs& a, Context& c) {
        _logout(a, c);
    };
    _handlers["/users"] = [this](const CommandArgs& a, Context& c) {
        _users(a, c);
    };
    _handlers["/user"] = [this](const CommandArgs& a, Context& c) {
        _user(a, c);
    };
    _handlers["/send"] = [this](const CommandArgs& a, Context& c) {
        _send(a, c);
    };
    _handlers["/messages"] = [this](const CommandArgs& a, Context& c) {
        _messages(a, c);
    };
    _handlers["/subscribe"] = [this](const CommandArgs& a, Context& c) {
        _subscribe(a, c);
    };
    _handlers["/subscribed"] = [this](const CommandArgs& a, Context& c) {
        _subscribed(a, c);
    };
    _handlers["/unsubscribe"] = [this](const CommandArgs& a, Context& c) {
        _unsubscribe(a, c);
    };
    _handlers["/use"] = [this](const CommandArgs& a, Context& c) {
        _use(a, c);
    };
    _handlers["/create"] = [this](const CommandArgs& a, Context& c) {
        _create(a, c);
    };
    _handlers["/list"] = [this](const CommandArgs& a, Context& c) {
        _list(a, c);
    };
    _handlers["/info"] = [this](const CommandArgs& a, Context& c) {
        _info(a, c);
    };
}

bool CommandDispatcher::_validateArgs(
    const CommandArgs& args, const std::size_t expectedCount,
    const std::vector<std::size_t>& maxLengths, const std::string& usage) {
    if (args.size() != expectedCount) {
        std::cout << "[ERROR] no right arg number. Usage : " << usage << "\n";
        return false;
    }
    for (std::size_t i = 0; i < args.size(); ++i) {
        std::size_t const maxLen =
            (i < maxLengths.size()) ? maxLengths.at(i) : 0;
        if (maxLen > 0 && args.at(i).size() > maxLen) {
            std::cout << "[ERROR] the arg " << (i + 1) << " is too big (max "
                      << maxLen << ").\n";
            return false;
        }
    }
    return true;
}

bool CommandDispatcher::_hasTeam(const Context& ctx) {
    return ctx.team_uuid != INITIAL_STATE && !ctx.team_uuid.empty();
}
bool CommandDispatcher::_hasChannel(const Context& ctx) {
    return ctx.channel_uuid != INITIAL_STATE && !ctx.channel_uuid.empty();
}
bool CommandDispatcher::_hasThread(const Context& ctx) {
    return ctx.thread_uuid != INITIAL_STATE && !ctx.thread_uuid.empty();
}

mtp_header_t CommandDispatcher::_makeHeader(CommandCode cmd,
                                            uint32_t payloadLen) {
    mtp_header_t h{};
    h.signature = MTP_SIGNATURE;
    h.packet_type = static_cast<uint8_t>(PacketType::PACKET_REQUEST);
    h.reserved = 0;
    h.command_code = static_cast<uint16_t>(cmd);
    h.status_code = 0;
    h.payload_length = payloadLen;
    return hostToNetworkHeader(h);
}

bool CommandDispatcher::dispatch(const ParseResult& parsed, Context& ctx) {
    if (!parsed.ok) {
        std::cout << "[ERROR] " << parsed.error << "\n";
        return false;
    }
    auto it = _handlers.find(parsed.command);
    if (it == _handlers.end()) {
        std::cout << "[ERROR] UNKNOWn Command : " << parsed.command << "\n";
        return false;
    }
    it->second(parsed.args, ctx);
    return true;
}

void CommandDispatcher::_help(const CommandArgs& /*unused*/,
                              Context& /*unused*/) {
    std::cout
        << "COMMANDS :\n"
        << "  /help\n"
        << "  /login [\"user_name\"]\n"
        << "  /logout\n"
        << "  /users\n"
        << "  /user [\"user_uuid\"]\n"
        << "  /send [\"user_uuid\"] [\"message_body\"]\n"
        << "  /messages [\"user_uuid\"]\n"
        << "  /subscribe [\"team_uuid\"]\n"
        << "  /subscribed ?[\"team_uuid\"]\n"
        << "  /unsubscribe [\"team_uuid\"]\n"
        << "  /use ?[\"team_uuid\"] ?[\"channel_uuid\"] ?[\"thread_uuid\"]\n"
        << "  /create\n"
        << "  /list\n"
        << "  /info\n";
}

void CommandDispatcher::_login(const CommandArgs& args,
                               Context& /*unused*/) const {
    if (!_validateArgs(args, 1, {MAX_NAME_LENGTH}, "/login [\"user_name\"]")) {
        return;
    }
    req_login_t payload{};
    std::strncpy(payload.user_name, args.at(0).c_str(), MAX_NAME_LENGTH - 1);
    auto const h = _makeHeader(CommandCode::CMD_LOGIN, sizeof(payload));
    _sendFn(h, &payload);
}

void CommandDispatcher::_logout(const CommandArgs& args,
                                Context& /*unused*/) const {
    if (!_validateArgs(args, 0, {}, "/logout")) {
        return;
    }

    auto const h = _makeHeader(CommandCode::CMD_LOGOUT, 0);
    _sendFn(h, nullptr);
}

void CommandDispatcher::_users(const CommandArgs& args,
                               Context& /*unused*/) const {
    if (!_validateArgs(args, 0, {}, "/users")) {
        return;
    }

    auto const h = _makeHeader(CommandCode::CMD_USERS, 0);
    _sendFn(h, nullptr);
}

void CommandDispatcher::_user(const CommandArgs& args,
                              Context& /*unused*/) const {
    if (!_validateArgs(args, 1, {UUID_LENGTH - 1}, "/user [\"user_uuid\"]")) {
        return;
    }

    req_user_t payload{};
    std::strncpy(payload.user_uuid, args.at(0).c_str(), UUID_LENGTH);

    auto const h = _makeHeader(CommandCode::CMD_USER, sizeof(payload));
    _sendFn(h, &payload);
}

void CommandDispatcher::_send(const CommandArgs& args,
                              Context& /*unused*/) const {
    if (!_validateArgs(args, 2, {UUID_LENGTH, MAX_BODY_LENGTH},
                       R"(/send ["user_uuid"] ["message_body"])")) {
        return;
    }
    req_send_t payload{};
    std::strncpy(payload.receiver_uuid, args.at(0).c_str(), UUID_LENGTH);
    std::strncpy(payload.body, args.at(1).c_str(), MAX_BODY_LENGTH - 1);
    auto const h = _makeHeader(CommandCode::CMD_SEND, sizeof(payload));
    _sendFn(h, &payload);
}

void CommandDispatcher::_messages(const CommandArgs& args,
                                  Context& /*unused*/) const {
    if (!_validateArgs(args, 1, {UUID_LENGTH}, "/messages [\"user_uuid\"]")) {
        return;
    }
    req_messages_t payload{};
    std::strncpy(payload.user_uuid, args.at(0).c_str(), UUID_LENGTH);
    auto const h = _makeHeader(CommandCode::CMD_MESSAGES, sizeof(payload));
    _sendFn(h, &payload);
}

void CommandDispatcher::_subscribe(const CommandArgs& args,
                                   Context& /*unused*/) const {
    if (!_validateArgs(args, 1, {UUID_LENGTH}, "/subscribe [\"team_uuid\"]")) {
        return;
    }
    req_subscribe_t payload{};
    std::strncpy(payload.team_uuid, args.at(0).c_str(), UUID_LENGTH);
    auto const h = _makeHeader(CommandCode::CMD_SUBSCRIBE, sizeof(payload));
    _sendFn(h, &payload);
}

void CommandDispatcher::_subscribed(const CommandArgs& args,
                                    Context& /*unused*/) const {
    if (args.size() > 1) {
        std::cout << "[ERROR] Usage : /subscribed ?[\"team_uuid\"]\n";
        return;
    }
    if (args.size() == 1 && args.at(0).size() >= UUID_LENGTH) {
        std::cout << "[ERROR] UUID too big (max " << UUID_LENGTH - 1 << ")\n";
        return;
    }
    if (args.empty()) {
        auto const h = _makeHeader(CommandCode::CMD_SUBSCRIBED, 0);
        _sendFn(h, nullptr);
    } else {
        req_subscribed_t payload{};
        std::strncpy(payload.team_uuid, args.at(0).c_str(), UUID_LENGTH);
        auto const h =
            _makeHeader(CommandCode::CMD_SUBSCRIBED, sizeof(payload));
        _sendFn(h, &payload);
    }
}

void CommandDispatcher::_unsubscribe(const CommandArgs& args,
                                     Context& /*unused*/) const {
    if (!_validateArgs(args, 1, {UUID_LENGTH},
                       "/unsubscribe [\"team_uuid\"]")) {
        return;
    }
    req_subscribe_t payload{};
    std::strncpy(payload.team_uuid, args.at(0).c_str(), UUID_LENGTH);
    auto const h = _makeHeader(CommandCode::CMD_UNSUBSCRIBE, sizeof(payload));
    _sendFn(h, &payload);
}

void CommandDispatcher::_use(const CommandArgs& args, Context& ctx) {
    if (args.size() > 3) {
        std::cout << "[ERROR] Usage : /use ?[\"team_uuid\"] "
                     "?[\"channel_uuid\"] ?[\"thread_uuid\"]\n";
        return;
    }
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args.at(i).size() > UUID_LENGTH) {
            std::cout << "[ERROR] UUID " << (i + 1) << " too big (max "
                      << UUID_LENGTH << ")\n";
            return;
        }
    }
    ctx.team_uuid = std::string(INITIAL_STATE);
    ctx.channel_uuid = std::string(INITIAL_STATE);
    ctx.thread_uuid = std::string(INITIAL_STATE);
    if (args.size() >= 1) {
        ctx.team_uuid = args.at(0);
    }
    if (args.size() >= 2) {
        ctx.channel_uuid = args.at(1);
    }
    if (args.size() >= 3) {
        ctx.thread_uuid = args.at(2);
    }
}

void CommandDispatcher::_create(const CommandArgs& args, Context& ctx) const {
    if (_hasTeam(ctx) && _hasChannel(ctx) && _hasThread(ctx)) {
        if (!_validateArgs(args, 1, {MAX_BODY_LENGTH},
                           "/create [\"comment_body\"]")) {
            return;
        }
        req_create_reply_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.channel_uuid, ctx.channel_uuid.c_str(),
                     UUID_LENGTH);
        std::strncpy(payload.thread_uuid, ctx.thread_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.body, args.at(0).c_str(), MAX_BODY_LENGTH - 1);

        auto const h =
            _makeHeader(CommandCode::CMD_CREATE_REPLY, sizeof(payload));
        _sendFn(h, &payload);
    } else if (_hasTeam(ctx) && _hasChannel(ctx)) {
        if (!_validateArgs(args, 2, {MAX_NAME_LENGTH, MAX_BODY_LENGTH},
                           R"(/create ["thread_title"] ["thread_message"])")) {
            return;
        }
        req_create_thread_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.channel_uuid, ctx.channel_uuid.c_str(),
                     UUID_LENGTH);
        std::strncpy(payload.title, args.at(0).c_str(), MAX_NAME_LENGTH - 1);
        std::strncpy(payload.body, args.at(1).c_str(), MAX_BODY_LENGTH - 1);

        auto const h =
            _makeHeader(CommandCode::CMD_CREATE_THREAD, sizeof(payload));
        _sendFn(h, &payload);
    } else if (_hasTeam(ctx)) {
        if (!_validateArgs(
                args, 2, {MAX_NAME_LENGTH, MAX_DESCRIPTION_LENGTH},
                R"(/create ["channel_name"] ["channel_description"])")) {
            return;
        }
        req_create_channel_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.name, args.at(0).c_str(), MAX_NAME_LENGTH - 1);
        std::strncpy(payload.description, args.at(1).c_str(),
                     MAX_DESCRIPTION_LENGTH - 1);
        auto const h =
            _makeHeader(CommandCode::CMD_CREATE_CHANNEL, sizeof(payload));
        _sendFn(h, &payload);
    } else {
        if (!_validateArgs(args, 2, {MAX_NAME_LENGTH, MAX_DESCRIPTION_LENGTH},
                           R"(/create ["team_name"] ["team_description"])")) {
            return;
        }
        req_create_team_t payload{};
        std::strncpy(payload.name, args.at(0).c_str(), MAX_NAME_LENGTH - 1);
        std::strncpy(payload.description, args.at(1).c_str(),
                     MAX_DESCRIPTION_LENGTH - 1);
        auto const h =
            _makeHeader(CommandCode::CMD_CREATE_TEAM, sizeof(payload));
        _sendFn(h, &payload);
    }
}

void CommandDispatcher::_list(const CommandArgs& args, Context& ctx) const {
    if (!_validateArgs(args, 0, {}, "/list")) {
        return;
    }

    if (_hasTeam(ctx) && _hasChannel(ctx) && _hasThread(ctx)) {
        req_list_replies_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.channel_uuid, ctx.channel_uuid.c_str(),
                     UUID_LENGTH);
        std::strncpy(payload.thread_uuid, ctx.thread_uuid.c_str(), UUID_LENGTH);
        auto const h =
            _makeHeader(CommandCode::CMD_LIST_REPLIES, sizeof(payload));
        _sendFn(h, &payload);

    } else if (_hasTeam(ctx) && _hasChannel(ctx)) {
        req_list_threads_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.channel_uuid, ctx.channel_uuid.c_str(),
                     UUID_LENGTH);
        auto const h =
            _makeHeader(CommandCode::CMD_LIST_THREADS, sizeof(payload));
        _sendFn(h, &payload);
    } else if (_hasTeam(ctx)) {
        req_list_channels_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        auto const h =
            _makeHeader(CommandCode::CMD_LIST_CHANNELS, sizeof(payload));
        _sendFn(h, &payload);

    } else {
        auto const h = _makeHeader(CommandCode::CMD_LIST_TEAMS, 0);
        _sendFn(h, nullptr);
    }
}

void CommandDispatcher::_info(const CommandArgs& args, Context& ctx) const {
    if (!_validateArgs(args, 0, {}, "/info")) {
        return;
    }
    if (_hasTeam(ctx) && _hasChannel(ctx) && _hasThread(ctx)) {
        req_info_thread_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.channel_uuid, ctx.channel_uuid.c_str(),
                     UUID_LENGTH);
        std::strncpy(payload.thread_uuid, ctx.thread_uuid.c_str(), UUID_LENGTH);
        auto const h =
            _makeHeader(CommandCode::CMD_INFO_THREAD, sizeof(payload));
        _sendFn(h, &payload);
    } else if (_hasTeam(ctx) && _hasChannel(ctx)) {
        req_info_channel_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        std::strncpy(payload.channel_uuid, ctx.channel_uuid.c_str(),
                     UUID_LENGTH);
        auto const h =
            _makeHeader(CommandCode::CMD_INFO_CHANNEL, sizeof(payload));
        _sendFn(h, &payload);
    } else if (_hasTeam(ctx)) {
        req_info_team_t payload{};
        std::strncpy(payload.team_uuid, ctx.team_uuid.c_str(), UUID_LENGTH);
        auto const h = _makeHeader(CommandCode::CMD_INFO_TEAM, sizeof(payload));
        _sendFn(h, &payload);

    } else {
        auto const h = _makeHeader(CommandCode::CMD_INFO_USER, 0);
        _sendFn(h, nullptr);
    }
}

}  // namespace client
