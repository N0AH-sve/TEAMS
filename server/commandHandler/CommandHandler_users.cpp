#include <cstring>
#include <vector>

#include "../clientHandler/ClientHandler.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"

void CommandHandler::_handleUsers(const int fd) {
    const auto& users = _dataStore.get().getUsers();

    std::vector<resp_user_t> entries;
    entries.reserve(users.size());

    for (const auto& [_, user] : users) {
        resp_user_t entry{};
        ch_helpers::copyToFixedBuffer(entry.user_uuid, user.uuid);
        ch_helpers::copyToFixedBuffer(entry.user_name, user.name);
        entry.is_logged_in = user.is_connected ? 1 : 0;
        entries.push_back(entry);
    }

    const auto payloadLength =
        static_cast<uint32_t>(entries.size() * sizeof(resp_user_t));
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_USERS,
                    StatusCode::STATUS_OK, payloadLength);
    _clientHandler.get().send(fd, response,
                              entries.empty() ? nullptr : entries.data());
}

void CommandHandler::_handleUser(const int fd, const uint8_t* payload) {
    req_user_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string userUuid = ch_helpers::toStdString(request.user_uuid);

    const auto userOpt = _dataStore.get().findUserById(userUuid);
    if (!userOpt.has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_USER,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto& user = userOpt->get();
    resp_user_t entry{};
    ch_helpers::copyToFixedBuffer(entry.user_uuid, user.uuid);
    ch_helpers::copyToFixedBuffer(entry.user_name, user.name);
    entry.is_logged_in = user.is_connected ? 1 : 0;

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_USER,
                    StatusCode::STATUS_OK, sizeof(resp_user_t));
    _clientHandler.get().send(fd, response, &entry);
}

void CommandHandler::_handleSend(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleMessages(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoUser(const int fd) {
    const auto& userUuid = _fdToUuid.at(fd);
    const auto userOpt = _dataStore.get().findUserById(userUuid);
    if (!userOpt.has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_USER,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto& user = userOpt->get();
    resp_login_t info{};
    ch_helpers::copyToFixedBuffer(info.user_uuid, user.uuid);
    ch_helpers::copyToFixedBuffer(info.user_name, user.name);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_USER,
                    StatusCode::STATUS_OK, sizeof(resp_login_t));
    _clientHandler.get().send(fd, response, &info);
}
