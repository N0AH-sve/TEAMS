#include <uuid/uuid.h>

#include <cstring>

#include "../clientHandler/ClientHandler.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"

extern "C" {
#include "logging_server.h"
}

void CommandHandler::_doLogout(const int fd, const bool sendResponse) {
    const auto session = _fdToUuid.find(fd);
    if (session == _fdToUuid.end()) {
        if (sendResponse) {
            const auto response = _makeHeader(
                PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGOUT,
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
    ch_helpers::copyToFixedBuffer(eventPayload.user_uuid, user.uuid);
    ch_helpers::copyToFixedBuffer(eventPayload.user_name, user.name);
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
    const std::string userName = ch_helpers::toStdString(request.user_name);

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
    ch_helpers::copyToFixedBuffer(loginResponse.user_uuid, user.uuid);
    ch_helpers::copyToFixedBuffer(loginResponse.user_name, user.name);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LOGIN,
                    StatusCode::STATUS_OK, sizeof(resp_login_t));
    _clientHandler.get().send(fd, response, &loginResponse);

    evt_user_status_t eventPayload{};
    ch_helpers::copyToFixedBuffer(eventPayload.user_uuid, user.uuid);
    ch_helpers::copyToFixedBuffer(eventPayload.user_name, user.name);
    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_USER_LOGGED_IN,
                    StatusCode::STATUS_OK, sizeof(evt_user_status_t));
    _broadcastToLoggedIn(fd, eventHeader, &eventPayload);
}

void CommandHandler::_handleLogout(const int fd) { _doLogout(fd, true); }
