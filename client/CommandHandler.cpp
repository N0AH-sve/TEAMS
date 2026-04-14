/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler
*/

#include "CommandHandler.hpp"

/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler - parsing + dispatch des commandes CLI
*/

#include <iostream>
#include <sstream>

#include "CommandHandler.hpp"

namespace client {

std::optional<std::string> CommandParser::extractQuoted(const std::string& line,
                                                        std::size_t& pos) {
    while (pos < line.size() && line.at(pos) == ' ') {
        ++pos;
    }
    if (pos >= line.size() || line.at(pos) != '"') {
        return std::nullopt;
    }
    ++pos;
    std::string result;
    while (pos < line.size() && line.at(pos) != '"') {
        if (line.at(pos) == '\\' && pos + 1 < line.size() &&
            line.at(pos + 1) == '"') {
            result += '"';
            pos += 2;
        } else {
            result += line.at(pos++);
        }
    }
    if (pos >= line.size()) {
        return std::nullopt;
    }
    ++pos;
    return result;
}

ParseResult CommandParser::parse(const std::string& line) {
    ParseResult res;

    if (line.empty() || line.at(0) != '/') {
        res.error = "error : no find character '/' at the beginning !!!!";
        return res;
    }
    std::size_t const spacePos = line.find(' ');
    res.command =
        (spacePos == std::string::npos) ? line : line.substr(0, spacePos);
    static const std::vector<std::string> noArgCmds = {
        "/help", "/logout", "/users", "/list", "/info", "/create"};
    std::size_t pos = (spacePos == std::string::npos) ? line.size() : spacePos;
    while (pos < line.size() && line.at(pos) == ' ') {
        ++pos;
    }
    while (pos < line.size()) {
        while (pos < line.size() && line.at(pos) == ' ') {
            ++pos;
        }
        if (pos >= line.size()) {
            break;
        }
        auto arg = extractQuoted(line, pos);
        if (!arg.has_value()) {
            res.error = "need quotes around the arg(s)";
            return res;
        }
        res.args.push_back(std::move(*arg));
    }
    res.ok = true;
    return res;
}

CommandDispatcher::CommandDispatcher() {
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
    const std::vector<std::size_t>& maxLengths,
    const std::string& usage) const {
    if (args.size() != expectedCount) {
        std::cout << "[ERROR] no right arg number. Usage : " << usage << "\n";
        return false;
    }
    for (std::size_t i = 0; i < args.size(); ++i) {
        std::size_t const maxLen =
            (i < maxLengths.size()) ? maxLengths.at(i) : 0;
        if (maxLen > 0 && args.at(i).size() > maxLen) {
            std::cout << "[ERROR] the arg " << (i + 1) << " is too big ("
                      << maxLen << ").\n";
            return false;
        }
    }
    return true;
}

bool CommandDispatcher::_hasTeam(const Context& ctx) const {
    return ctx.team_uuid != INITIAL_STATE && !ctx.team_uuid.empty();
}
bool CommandDispatcher::_hasChannel(const Context& ctx) const {
    return ctx.channel_uuid != INITIAL_STATE && !ctx.channel_uuid.empty();
}
bool CommandDispatcher::_hasThread(const Context& ctx) const {
    return ctx.thread_uuid != INITIAL_STATE && !ctx.thread_uuid.empty();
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
        << "  /create \n"
        << "  /list   \n"
        << "  /info   \n";
}

void CommandDispatcher::_login(const CommandArgs& args, Context& /*unused*/) {
    if (!_validateArgs(args, 1, {MAX_NAME_LENGTH}, "/login [\"user_name\"]")) {
        return;
    }
    // std::cout << "[TODO] Envoyer LOGIN pour user : " << args[0] << "\n";
}

void CommandDispatcher::_logout(const CommandArgs& args, Context& /*unused*/) {
    if (!_validateArgs(args, 0, {}, "/logout")) {
        return;
    }
    // std::cout << "[TODO] Envoyer LOGOUT\n";
}

void CommandDispatcher::_users(const CommandArgs& args, Context& /*unused*/) {
    if (!_validateArgs(args, 0, {}, "/users")) {
        return;
    }
    // std::cout << "[TODO] Envoyer USERS\n";
}

void CommandDispatcher::_user(const CommandArgs& args, Context& /*unused*/) {
    if (!_validateArgs(args, 1, {UUID_LENGTH}, "/user [\"user_uuid\"]")) {
        return;
    }
    // std::cout << "[TODO] Envoyer USER " << args[0] << "\n";
}

void CommandDispatcher::_send(const CommandArgs& args, Context& /*unused*/) {
    if (!_validateArgs(args, 2, {UUID_LENGTH, MAX_BODY_LENGTH},
                       "/send [\"user_uuid\"] [\"message_body\"]"))
        return;
    std::cout << "[TODO] Envoyer SEND to=" << args[0] << " msg=" << args[1]
              << "\n";
}

void CommandDispatcher::_messages(const CommandArgs& args,
                                  Context& /*unused*/) {
    if (!_validateArgs(args, 1, {UUID_LENGTH}, "/messages [\"user_uuid\"]")) {
        return;
    }
    // std::cout << "[TODO] Envoyer MESSAGES for=" << args[0] << "\n";
}

void CommandDispatcher::_subscribe(const CommandArgs& args,
                                   Context& /*unused*/) {
    if (!_validateArgs(args, 1, {UUID_LENGTH}, "/subscribe [\"team_uuid\"]")) {
        return;
    }
    // std::cout << "[TODO] Envoyer SUBSCRIBE team=" << args[0] << "\n";
}

void CommandDispatcher::_subscribed(const CommandArgs& args,
                                    Context& /*unused*/) {
    if (args.size() > 1) {
        std::cout << "[ERROR] Usage : /subscribed ?[\"team_uuid\"]\n";
        return;
    }
    if (args.size() == 1 && args[0].size() > UUID_LENGTH) {
        std::cout << "[ERROR] UUID too big (max " << UUID_LENGTH << ")\n";
        return;
    }
    if (args.empty()) {
        // std::cout << "[TODO] Envoyer SUBSCRIBED (toutes les équipes)\n";
    } else {
        // std::cout << "[TODO] Envoyer SUBSCRIBED team=" << args[0] << "\n";
    }
}

void CommandDispatcher::_unsubscribe(const CommandArgs& args,
                                     Context& /*unused*/) {
    if (!_validateArgs(args, 1, {UUID_LENGTH},
                       "/unsubscribe [\"team_uuid\"]")) {
        return;
    }
    // std::cout << "[TODO] Envoyer UNSUBSCRIBE team=" << args[0] << "\n";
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
    if (args.size() >= 1) ctx.team_uuid = args.at(0);
    if (args.size() >= 2) ctx.channel_uuid = args.at(1);
    if (args.size() >= 3) ctx.thread_uuid = args.at(2);
    std::cout << "[CTX] team=" << ctx.team_uuid
              << " channel=" << ctx.channel_uuid
              << " thread=" << ctx.thread_uuid << "\n";
}

void CommandDispatcher::_create(const CommandArgs& args, Context& ctx) {
    if (_hasTeam(ctx) && _hasChannel(ctx) && _hasThread(ctx)) {
        if (!_validateArgs(args, 1, {MAX_BODY_LENGTH},
                           "/create [\"comment_body\"]")) {
            return;
        }
        std::cout << "[TODO] CREATE reply body=" << args.at(0) << "\n";
    } else if (_hasTeam(ctx) && _hasChannel(ctx)) {
        if (!_validateArgs(args, 2, {MAX_NAME_LENGTH, MAX_BODY_LENGTH},
                           "/create [\"thread_title\"] [\"thread_message\"]")) {
            return;
        }
        std::cout << "[TODO] CREATE thread title=" << args.at(0)
                  << " msg=" << args.at(1) << "\n";
    } else if (_hasTeam(ctx)) {
        if (!_validateArgs(
                args, 2, {MAX_NAME_LENGTH, MAX_DESCRIPTION_LENGTH},
                "/create [\"channel_name\"] [\"channel_description\"]")) {
            return;
        }
        std::cout << "[TODO] CREATE channel name=" << args.at(0)
                  << " desc=" << args.at(1) << "\n";
    } else {
        if (!_validateArgs(args, 2, {MAX_NAME_LENGTH, MAX_DESCRIPTION_LENGTH},
                           "/create [\"team_name\"] [\"team_description\"]")) {
            return;
        }
        std::cout << "[TODO] CREATE team name=" << args.at(0)
                  << " desc=" << args.at(1) << "\n";
    }
}

void CommandDispatcher::_list(const CommandArgs& args, Context& ctx) {
    if (!_validateArgs(args, 0, {}, "/list")) {
        return;
    }

    if (_hasTeam(ctx) && _hasChannel(ctx) && _hasThread(ctx)) {
        std::cout << "[TODO] LIST replies\n";
    } else if (_hasTeam(ctx) && _hasChannel(ctx)) {
        std::cout << "[TODO] LIST threads\n";
    } else if (_hasTeam(ctx)) {
        std::cout << "[TODO] LIST channels\n";
    } else {
        std::cout << "[TODO] LIST teams\n";
    }
}

void CommandDispatcher::_info(const CommandArgs& args, Context& ctx) {
    if (!_validateArgs(args, 0, {}, "/info")) {
        return;
    }

    if (_hasTeam(ctx) && _hasChannel(ctx) && _hasThread(ctx)) {
        std::cout << "[TODO] INFO thread=" << ctx.thread_uuid << "\n";
    } else if (_hasTeam(ctx) && _hasChannel(ctx)) {
        std::cout << "[TODO] INFO channel=" << ctx.channel_uuid << "\n";
    } else if (_hasTeam(ctx)) {
        std::cout << "[TODO] INFO team=" << ctx.team_uuid << "\n";
    } else {
        std::cout << "[TODO] INFO current user\n";
    }
}

}  // namespace client
