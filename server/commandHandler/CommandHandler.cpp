#include "CommandHandler.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <uuid/uuid.h>

#include "../clientHandler/ClientHandler.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"

extern "C" {
#include "logging_server.h"
}

namespace {
template <size_t N>
std::string toStdString(const char (&source)[N]) {
    return {source, strnlen(source, N - 1)};
}

template <size_t N>
void copyToFixedBuffer(char (&destination)[N], const std::string& source) {
    const auto length = std::min(source.size(), N - 1);
    if (length > 0) {
        std::memcpy(destination, source.data(), length);
    }
    destination[length] = '\0';
}
}  // namespace

CommandHandler::CommandHandler(DataStore& store, ClientHandler& handler)
    : _dataStore(store), _clientHandler(handler) {
    _initHandlers();
}

void CommandHandler::_initHandlers() {
    _handlers[CommandCode::CMD_LOGIN] =
        [this](int fd, const mtp_header_t& header, const uint8_t* payload) {
            _handleLogin(fd, header, payload);
        };
    _handlers[CommandCode::CMD_LOGOUT] =
        [this](int fd, const mtp_header_t&, const uint8_t*) {
            _handleLogout(fd);
        };
    _handlers[CommandCode::CMD_USERS] =
        [this](int fd, const mtp_header_t&, const uint8_t*) { _handleUsers(fd); };
    _handlers[CommandCode::CMD_USER] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleUser(fd, payload);
        };
    _handlers[CommandCode::CMD_SEND] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleSend(fd, payload);
        };
    _handlers[CommandCode::CMD_MESSAGES] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleMessages(fd, payload);
        };
    _handlers[CommandCode::CMD_SUBSCRIBE] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleSubscribe(fd, payload);
        };
    _handlers[CommandCode::CMD_SUBSCRIBED] =
        [this](int fd, const mtp_header_t& header, const uint8_t* payload) {
            _handleSubscribed(fd, header, payload);
        };
    _handlers[CommandCode::CMD_UNSUBSCRIBE] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleUnsubscribe(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_TEAM] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateTeam(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_CHANNEL] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateChannel(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_THREAD] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateThread(fd, payload);
        };
    _handlers[CommandCode::CMD_CREATE_REPLY] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleCreateReply(fd, payload);
        };
    _handlers[CommandCode::CMD_LIST_TEAMS] =
        [this](int fd, const mtp_header_t&, const uint8_t*) {
            _handleListTeams(fd);
        };
    _handlers[CommandCode::CMD_LIST_CHANNELS] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleListChannels(fd, payload);
        };
    _handlers[CommandCode::CMD_LIST_THREADS] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleListThreads(fd, payload);
        };
    _handlers[CommandCode::CMD_LIST_REPLIES] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleListReplies(fd, payload);
        };
    _handlers[CommandCode::CMD_INFO_USER] =
        [this](int fd, const mtp_header_t&, const uint8_t*) {
            _handleInfoUser(fd);
        };
    _handlers[CommandCode::CMD_INFO_TEAM] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleInfoTeam(fd, payload);
        };
    _handlers[CommandCode::CMD_INFO_CHANNEL] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleInfoChannel(fd, payload);
        };
    _handlers[CommandCode::CMD_INFO_THREAD] =
        [this](int fd, const mtp_header_t&, const uint8_t* payload) {
            _handleInfoThread(fd, payload);
        };
}

mtp_header_t CommandHandler::_makeHeader(const PacketType packetType,
                                         const CommandCode command,
                                         const StatusCode status,
                                         const uint32_t payloadLength) {
    mtp_header_t header{};
    header.signature = MTP_SIGNATURE;
    header.packet_type = static_cast<uint8_t>(packetType);
    header.reserved = 0;
    header.command_code = static_cast<uint16_t>(command);
    header.status_code = static_cast<uint16_t>(status);
    header.payload_length = payloadLength;
    return header;
}

void CommandHandler::handle(const int fd, const mtp_header_t& header,
                            const uint8_t* payload) {
    const auto command = static_cast<CommandCode>(header.command_code);
    const auto handler = _handlers.find(command);

    if (handler == _handlers.end()) {
        const auto response = _makeHeader(PacketType::PACKET_RESPONSE, command,
                                          StatusCode::STATUS_ERROR_UNKNOWN, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (command != CommandCode::CMD_LOGIN && command != CommandCode::CMD_LOGOUT &&
        !_requireLoggedIn(fd, command)) {
        return;
    }

    handler->second(fd, header, payload);
}

void CommandHandler::onDisconnect(const int fd) { _doLogout(fd, false); }

bool CommandHandler::_requireLoggedIn(const int fd, const CommandCode cmd) {
    if (_fdToUuid.contains(fd)) {
        return true;
    }
    const auto response = _makeHeader(PacketType::PACKET_RESPONSE, cmd,
                                      StatusCode::STATUS_ERROR_NOT_LOGGED_IN, 0);
    _clientHandler.get().send(fd, response, nullptr);
    return false;
}

void CommandHandler::_broadcastToLoggedIn(const int excludeFd,
                                          const mtp_header_t& header,
                                          const void* payload) {
    for (const auto& [fd, _] : _fdToUuid) {
        if (fd == excludeFd) {
            continue;
        }
        _clientHandler.get().send(fd, header, payload);
    }
}

void CommandHandler::_doLogout(const int fd, const bool sendResponse) {
    const auto session = _fdToUuid.find(fd);
    if (session == _fdToUuid.end()) {
        if (sendResponse) {
            const auto response =
                _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGOUT,
                            StatusCode::STATUS_ERROR_NOT_LOGGED_IN, 0);
            _clientHandler.get().send(fd, response, nullptr);
        }
        return;
    }

    const std::string userUuid = session->second;
    _fdToUuid.erase(session);

    const auto userOpt = _dataStore.get().findUserById(userUuid);
    if (!userOpt.has_value()) {
        return;
    }

    auto& user = userOpt->get();
    user.is_connected = false;
    server_event_user_logged_out(user.uuid.c_str());

    if (sendResponse) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGOUT,
                        StatusCode::STATUS_OK, 0);
        _clientHandler.get().send(fd, response, nullptr);
    }

    evt_user_status_t eventPayload{};
    copyToFixedBuffer(eventPayload.user_uuid, user.uuid);
    copyToFixedBuffer(eventPayload.user_name, user.name);
    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_USER_LOGGED_OUT,
                    StatusCode::STATUS_OK, sizeof(evt_user_status_t));
    _broadcastToLoggedIn(fd, eventHeader, &eventPayload);
}

void CommandHandler::_handleLogin(const int fd, const mtp_header_t& header,
                                  const uint8_t* payload) {
    if (_fdToUuid.contains(fd)) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGIN,
                        StatusCode::STATUS_ERROR_ALREADY_LOGGED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (payload == nullptr || header.payload_length != sizeof(req_login_t)) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGIN,
                        StatusCode::STATUS_ERROR_BAD_REQUEST, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    req_login_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string userName = toStdString(request.user_name);

    auto userOpt = _dataStore.get().findUserByName(userName);

    if (!userOpt.has_value()) {
        uuid_t rawUuid;
        std::array<char, UUID_LENGTH> uuidBuffer{};
        uuid_generate(&rawUuid[0]);
        uuid_unparse_lower(&rawUuid[0], uuidBuffer.data());

        User newUser{};
        newUser.uuid = uuidBuffer.data();
        newUser.name = userName;
        newUser.is_connected = false;
        _dataStore.get().addUser(newUser);
        server_event_user_created(newUser.uuid.c_str(), newUser.name.c_str());
        userOpt = _dataStore.get().findUserByName(userName);
    }

    if (!userOpt.has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGIN,
                        StatusCode::STATUS_ERROR_UNKNOWN, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    auto& user = userOpt->get();
    user.is_connected = true;
    _fdToUuid[fd] = user.uuid;
    server_event_user_logged_in(user.uuid.c_str());

    resp_login_t loginResponse{};
    copyToFixedBuffer(loginResponse.user_uuid, user.uuid);
    copyToFixedBuffer(loginResponse.user_name, user.name);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGIN,
                    StatusCode::STATUS_OK, sizeof(resp_login_t));
    _clientHandler.get().send(fd, response, &loginResponse);

    evt_user_status_t eventPayload{};
    copyToFixedBuffer(eventPayload.user_uuid, user.uuid);
    copyToFixedBuffer(eventPayload.user_name, user.name);
    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_USER_LOGGED_IN,
                    StatusCode::STATUS_OK, sizeof(evt_user_status_t));
    _broadcastToLoggedIn(fd, eventHeader, &eventPayload);
}

void CommandHandler::_handleLogout(const int fd) { _doLogout(fd, true); }

void CommandHandler::_handleUsers(const int fd) {
    (void)fd;
}

void CommandHandler::_handleUser(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSend(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleMessages(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSubscribe(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSubscribed(const int fd, const mtp_header_t& header,
                                       const uint8_t* payload) {
    (void)fd;
    (void)header;
    (void)payload;
}

void CommandHandler::_handleUnsubscribe(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateTeam(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateChannel(const int fd,
                                          const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateThread(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateReply(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListTeams(const int fd) {
    (void)fd;
}

void CommandHandler::_handleListChannels(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListThreads(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListReplies(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoUser(const int fd) {
    (void)fd;
}

void CommandHandler::_handleInfoTeam(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoChannel(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoThread(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}
