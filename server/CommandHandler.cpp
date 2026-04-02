/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler
*/

#include "CommandHandler.hpp"

#include <cstring>
#include <uuid/uuid.h>

extern "C" {
#include "logging_server.h"
}

CommandHandler::CommandHandler(DataStore &store, ClientHandler &handler)
    : _dataStore(store), _clientHandler(handler)
{
}

void CommandHandler::handle(int fd, const mtp_header_t &header,
                            const uint8_t *payload)
{
    switch (static_cast<CommandCode>(header.command_code)) {
        case CMD_LOGIN:   _handleLogin(fd, payload);              return;
        case CMD_LOGOUT:  _handleLogout(fd);                      return;
        default: break;
    }

    if (!_requireLoggedIn(fd, static_cast<CommandCode>(header.command_code)))
        return;

    switch (static_cast<CommandCode>(header.command_code)) {
        case CMD_USERS:          _handleUsers(fd);                      break;
        case CMD_USER:           _handleUser(fd, payload);              break;
        case CMD_SEND:           _handleSend(fd, payload);              break;
        case CMD_MESSAGES:       _handleMessages(fd, payload);          break;
        case CMD_SUBSCRIBE:      _handleSubscribe(fd, payload);         break;
        case CMD_SUBSCRIBED:     _handleSubscribed(fd, header, payload);break;
        case CMD_UNSUBSCRIBE:    _handleUnsubscribe(fd, payload);       break;
        case CMD_CREATE_TEAM:    _handleCreateTeam(fd, payload);        break;
        case CMD_CREATE_CHANNEL: _handleCreateChannel(fd, payload);     break;
        case CMD_CREATE_THREAD:  _handleCreateThread(fd, payload);      break;
        case CMD_CREATE_REPLY:   _handleCreateReply(fd, payload);       break;
        case CMD_LIST_TEAMS:     _handleListTeams(fd);                  break;
        case CMD_LIST_CHANNELS:  _handleListChannels(fd, payload);      break;
        case CMD_LIST_THREADS:   _handleListThreads(fd, payload);       break;
        case CMD_LIST_REPLIES:   _handleListReplies(fd, payload);       break;
        case CMD_INFO_USER:      _handleInfoUser(fd);                   break;
        case CMD_INFO_TEAM:      _handleInfoTeam(fd, payload);          break;
        case CMD_INFO_CHANNEL:   _handleInfoChannel(fd, payload);       break;
        case CMD_INFO_THREAD:    _handleInfoThread(fd, payload);        break;
        default: {
            auto resp = _makeHeader(PACKET_RESPONSE,
                static_cast<CommandCode>(header.command_code),
                STATUS_ERROR_UNKNOWN, 0);
            _clientHandler.send(fd, resp, nullptr);
            break;
        }
    }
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

    User *user = nullptr;
    for (auto &[uuid, u] : _dataStore.users) {
        if (u.name == name) {
            user = &u;
            break;
        }
    }

    if (!user) {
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
        user = &_dataStore.users[uuid_str];
        server_event_user_created(uuid_str.c_str(), name.c_str());
    }

    user->is_connected = true;
    _fdToUuid[fd] = user->uuid;
    server_event_user_logged_in(user->uuid.c_str());

    resp_login_t body{};
    std::strncpy(body.user_uuid, user->uuid.c_str(), UUID_LENGTH - 1);
    std::strncpy(body.user_name, user->name.c_str(), MAX_NAME_LENGTH - 1);
    auto resp = _makeHeader(PACKET_RESPONSE, CMD_LOGIN, STATUS_OK,
                            sizeof(resp_login_t));
    _clientHandler.send(fd, resp, &body);

    evt_user_status_t evt{};
    std::strncpy(evt.user_uuid, user->uuid.c_str(), UUID_LENGTH - 1);
    std::strncpy(evt.user_name, user->name.c_str(), MAX_NAME_LENGTH - 1);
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
