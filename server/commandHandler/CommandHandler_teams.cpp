#include <uuid/uuid.h>

#include <array>
#include <cstring>

#include "../clientHandler/ClientHandler.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"
#include "Channel.hpp"
#include "Team.hpp"

extern "C" {
#include "logging_server.h"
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
    if (payload == nullptr) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_TEAM,
                        StatusCode::STATUS_ERROR_BAD_REQUEST, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    req_create_team_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string name = ch_helpers::toStdString(request.name);
    const std::string description = ch_helpers::toStdString(request.description);

    if (_dataStore.get().findTeamByName(name).has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_TEAM,
                        StatusCode::STATUS_ERROR_ALREADY_EXISTS, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    uuid_t rawUuid;
    std::array<char, UUID_LENGTH> uuidBuffer{};
    uuid_generate(&rawUuid[0]);
    uuid_unparse_lower(&rawUuid[0], uuidBuffer.data());

    Team newTeam{};
    newTeam.uuid = uuidBuffer.data();
    newTeam.name = name;
    newTeam.description = description;
    _dataStore.get().addTeam(newTeam);

    const std::string& creatorUuid = _fdToUuid.at(fd);
    server_event_team_created(newTeam.uuid.c_str(), newTeam.name.c_str(), creatorUuid.c_str());

    resp_team_t responsePayload{};
    ch_helpers::copyToFixedBuffer(responsePayload.uuid, newTeam.uuid);
    ch_helpers::copyToFixedBuffer(responsePayload.name, newTeam.name);
    ch_helpers::copyToFixedBuffer(responsePayload.description, newTeam.description);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_TEAM,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _clientHandler.get().send(fd, response, &responsePayload);

    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_TEAM_CREATED,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _broadcastToLoggedIn(fd, eventHeader, &responsePayload);
}

void CommandHandler::_handleCreateChannel(const int fd,
                                          const uint8_t* payload) {
    if (payload == nullptr) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_CHANNEL,
                        StatusCode::STATUS_ERROR_BAD_REQUEST, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    req_create_channel_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string name = ch_helpers::toStdString(request.name);
    const std::string description = ch_helpers::toStdString(request.description);

    if (!_dataStore.get().findTeamById(teamUuid).has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_CHANNEL,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const std::string& userUuid = _fdToUuid.at(fd);
    if (!_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_CHANNEL,
                        StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (_dataStore.get().findChannelByName(name, teamUuid).has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_CHANNEL,
                        StatusCode::STATUS_ERROR_ALREADY_EXISTS, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    uuid_t rawUuid;
    std::array<char, UUID_LENGTH> uuidBuffer{};
    uuid_generate(&rawUuid[0]);
    uuid_unparse_lower(&rawUuid[0], uuidBuffer.data());

    Channel newChannel{};
    newChannel.uuid = uuidBuffer.data();
    newChannel.team_uuid = teamUuid;
    newChannel.name = name;
    newChannel.description = description;
    _dataStore.get().addChannel(newChannel);

    server_event_channel_created(teamUuid.c_str(), newChannel.uuid.c_str(), newChannel.name.c_str());

    resp_channel_t responsePayload{};
    ch_helpers::copyToFixedBuffer(responsePayload.uuid, newChannel.uuid);
    ch_helpers::copyToFixedBuffer(responsePayload.name, newChannel.name);
    ch_helpers::copyToFixedBuffer(responsePayload.description, newChannel.description);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_CHANNEL,
                    StatusCode::STATUS_OK, sizeof(resp_channel_t));
    _clientHandler.get().send(fd, response, &responsePayload);

    evt_channel_created_t eventPayload{};
    ch_helpers::copyToFixedBuffer(eventPayload.team_uuid, teamUuid);
    ch_helpers::copyToFixedBuffer(eventPayload.uuid, newChannel.uuid);
    ch_helpers::copyToFixedBuffer(eventPayload.name, newChannel.name);
    ch_helpers::copyToFixedBuffer(eventPayload.description, newChannel.description);

    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_CHANNEL_CREATED,
                    StatusCode::STATUS_OK, sizeof(evt_channel_created_t));
    _broadcastToTeamSubscribers(fd, teamUuid, eventHeader, &eventPayload);
}

void CommandHandler::_handleCreateThread(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateReply(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListTeams(const int fd) { (void)fd; }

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
