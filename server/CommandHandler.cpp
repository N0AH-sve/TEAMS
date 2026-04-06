/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler
*/

#include "CommandHandler.hpp"

#include <algorithm>
#include <cstring>
#include <uuid/uuid.h>

extern "C" {
#include "logging_server.h"
}

CommandHandler::CommandHandler(DataStore &store, ClientHandler &handler)
    : _dataStore(store), _clientHandler(handler)
{
    _initHandlers();
}

void CommandHandler::_initHandlers()
{
    _handlers[CMD_LOGIN]          = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleLogin(fd, p); };
    _handlers[CMD_LOGOUT]         = [this](int fd, const mtp_header_t &, const uint8_t *) { _handleLogout(fd); };
    _handlers[CMD_USERS]          = [this](int fd, const mtp_header_t &, const uint8_t *) { _handleUsers(fd); };
    _handlers[CMD_USER]           = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleUser(fd, p); };
    _handlers[CMD_SEND]           = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleSend(fd, p); };
    _handlers[CMD_MESSAGES]       = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleMessages(fd, p); };
    _handlers[CMD_SUBSCRIBE]      = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleSubscribe(fd, p); };
    _handlers[CMD_SUBSCRIBED]     = [this](int fd, const mtp_header_t &h, const uint8_t *p) { _handleSubscribed(fd, h, p); };
    _handlers[CMD_UNSUBSCRIBE]    = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleUnsubscribe(fd, p); };
    _handlers[CMD_CREATE_TEAM]    = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleCreateTeam(fd, p); };
    _handlers[CMD_CREATE_CHANNEL] = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleCreateChannel(fd, p); };
    _handlers[CMD_CREATE_THREAD]  = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleCreateThread(fd, p); };
    _handlers[CMD_CREATE_REPLY]   = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleCreateReply(fd, p); };
    _handlers[CMD_LIST_TEAMS]     = [this](int fd, const mtp_header_t &, const uint8_t *) { _handleListTeams(fd); };
    _handlers[CMD_LIST_CHANNELS]  = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleListChannels(fd, p); };
    _handlers[CMD_LIST_THREADS]   = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleListThreads(fd, p); };
    _handlers[CMD_LIST_REPLIES]   = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleListReplies(fd, p); };
    _handlers[CMD_INFO_USER]      = [this](int fd, const mtp_header_t &, const uint8_t *) { _handleInfoUser(fd); };
    _handlers[CMD_INFO_TEAM]      = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleInfoTeam(fd, p); };
    _handlers[CMD_INFO_CHANNEL]   = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleInfoChannel(fd, p); };
    _handlers[CMD_INFO_THREAD]    = [this](int fd, const mtp_header_t &, const uint8_t *p) { _handleInfoThread(fd, p); };
}

void CommandHandler::handle(int fd, const mtp_header_t &header,
                            const uint8_t *payload)
{
    auto cmd = static_cast<CommandCode>(header.command_code);
    auto it = _handlers.find(cmd);

    if (it == _handlers.end()) {
        auto resp = _makeHeader(PACKET_RESPONSE, cmd, STATUS_ERROR_UNKNOWN, 0);
        _clientHandler.send(fd, resp, nullptr);
        return;
    }

    if (cmd != CMD_LOGIN && cmd != CMD_LOGOUT && !_requireLoggedIn(fd, cmd))
        return;

    it->second(fd, header, payload);
}

void CommandHandler::onDisconnect(int fd)
{
    _doLogout(fd, false);
}

mtp_header_t CommandHandler::_makeHeader(PacketType ptype, CommandCode cmd,
                                          StatusCode status, uint32_t payloadLen)
{
    mtp_header_t h{};
    h.signature     = MTP_SIGNATURE;
    h.packet_type   = static_cast<uint8_t>(ptype);
    h.reserved      = 0;
    h.command_code  = static_cast<uint16_t>(cmd);
    h.status_code   = static_cast<uint16_t>(status);
    h.payload_length = payloadLen;
    return h;
}

bool CommandHandler::_requireLoggedIn(int fd, CommandCode cmd)
{
    if (_fdToUuid.count(fd))
        return true;
    auto resp = _makeHeader(PACKET_RESPONSE, cmd, STATUS_ERROR_NOT_LOGGED_IN, 0);
    _clientHandler.send(fd, resp, nullptr);
    return false;
}

void CommandHandler::_broadcastToLoggedIn(int excludeFd,
                                           const mtp_header_t &header,
                                           const void *payload)
{
    for (auto &[fd, uuid] : _fdToUuid) {
        if (fd != excludeFd)
            _clientHandler.send(fd, header, payload);
    }
}

void CommandHandler::_doLogout(int fd, bool sendResponse)
{
    auto it = _fdToUuid.find(fd);
    if (it == _fdToUuid.end()) {
        if (sendResponse) {
            auto resp = _makeHeader(PACKET_RESPONSE, CMD_LOGOUT,
                                    STATUS_ERROR_NOT_LOGGED_IN, 0);
            _clientHandler.send(fd, resp, nullptr);
        }
        return;
    }

    std::string uuid = it->second;
    _fdToUuid.erase(it);

    auto &user = _dataStore.users.at(uuid);
    user.is_connected = false;
    server_event_user_logged_out(uuid.c_str());

    if (sendResponse) {
        auto resp = _makeHeader(PACKET_RESPONSE, CMD_LOGOUT, STATUS_OK, 0);
        _clientHandler.send(fd, resp, nullptr);
    }

    evt_user_status_t evt{};
    std::strncpy(evt.user_uuid, uuid.c_str(), UUID_LENGTH - 1);
    std::strncpy(evt.user_name, user.name.c_str(), MAX_NAME_LENGTH - 1);
    auto evt_hdr = _makeHeader(PACKET_EVENT, EVT_USER_LOGGED_OUT, STATUS_OK,
                               sizeof(evt_user_status_t));
    _broadcastToLoggedIn(fd, evt_hdr, &evt);
}

void CommandHandler::_handleLogin(int fd, const uint8_t *payload)
{
    if (_fdToUuid.count(fd)) {
        auto resp = _makeHeader(PACKET_RESPONSE, CMD_LOGIN,
                                STATUS_ERROR_ALREADY_LOGGED, 0);
        _clientHandler.send(fd, resp, nullptr);
        return;
    }

    const auto *req = reinterpret_cast<const req_login_t *>(payload);
    std::string name(req->user_name,
                     strnlen(req->user_name, MAX_NAME_LENGTH - 1));

    auto userIt = std::find_if(_dataStore.users.begin(), _dataStore.users.end(),
        [&name](const auto &pair) { return pair.second.name == name; });

    if (userIt == _dataStore.users.end()) {
        uuid_t raw;
        char buf[UUID_LENGTH];
        uuid_generate(raw);
        uuid_unparse_lower(raw, buf);

        std::string uuid_str(buf);
        User newUser;
        newUser.uuid         = uuid_str;
        newUser.name         = name;
        newUser.is_connected = false;
        _dataStore.users[uuid_str] = std::move(newUser);
        server_event_user_created(uuid_str.c_str(), name.c_str());
        userIt = _dataStore.users.find(uuid_str);
    }

    auto &user = userIt->second;
    user.is_connected = true;
    _fdToUuid[fd] = user.uuid;
    server_event_user_logged_in(user.uuid.c_str());

    resp_login_t body{};
    std::strncpy(body.user_uuid, user.uuid.c_str(), UUID_LENGTH - 1);
    std::strncpy(body.user_name, user.name.c_str(), MAX_NAME_LENGTH - 1);
    auto resp = _makeHeader(PACKET_RESPONSE, CMD_LOGIN, STATUS_OK,
                            sizeof(resp_login_t));
    _clientHandler.send(fd, resp, &body);

    evt_user_status_t evt{};
    std::strncpy(evt.user_uuid, user.uuid.c_str(), UUID_LENGTH - 1);
    std::strncpy(evt.user_name, user.name.c_str(), MAX_NAME_LENGTH - 1);
    auto evt_hdr = _makeHeader(PACKET_EVENT, EVT_USER_LOGGED_IN, STATUS_OK,
                               sizeof(evt_user_status_t));
    _broadcastToLoggedIn(fd, evt_hdr, &evt);
}

void CommandHandler::_handleLogout(int fd)
{
    _doLogout(fd, true);
}

void CommandHandler::_handleUsers(int fd) { (void)fd; }
void CommandHandler::_handleUser(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleSend(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleMessages(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleSubscribe(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleSubscribed(int fd, const mtp_header_t &header, const uint8_t *payload) { (void)fd; (void)header; (void)payload; }
void CommandHandler::_handleUnsubscribe(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleCreateTeam(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleCreateChannel(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleCreateThread(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleCreateReply(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleListTeams(int fd) { (void)fd; }
void CommandHandler::_handleListChannels(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleListThreads(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleListReplies(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleInfoUser(int fd) { (void)fd; }
void CommandHandler::_handleInfoTeam(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleInfoChannel(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
void CommandHandler::_handleInfoThread(int fd, const uint8_t *payload) { (void)fd; (void)payload; }
