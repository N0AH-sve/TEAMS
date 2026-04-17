#include <cstring>

#include "../clientHandler/ClientHandler.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "Protocol.hpp"
extern "C" {
#include "logging_server.h"
}
void CommandHandler::_handleSubscribe(int fd, const uint8_t* payload) {
    req_subscribe_t req{};
    std::memcpy(&req, payload, sizeof(req));

    std::string teamUuid = ch_helpers::toStdString(req.team_uuid);
    const std::string& userUuid = _fdToUuid.at(fd);
    if (!_dataStore.get().subscribeUserToTeam(userUuid, teamUuid)) {
        auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_SUBSCRIBE,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }
    server_event_user_subscribed(teamUuid.c_str(), userUuid.c_str());
    auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_SUBSCRIBE,
                    StatusCode::STATUS_OK, 0);
    _clientHandler.get().send(fd, response, nullptr);
}

void CommandHandler::_handleSubscribed(int fd, const mtp_header_t& header,
                                       const uint8_t* payload) {
    if (header.payload_length > 0) {
        req_subscribed_t req{};
        std::memcpy(&req, payload, sizeof(req));
        std::string teamUuid = ch_helpers::toStdString(req.team_uuid);

        auto users = _dataStore.get().getUsersByTeam(teamUuid);
        std::vector<resp_user_t> entries;
        for (const auto& user : users) {
            resp_user_t entry{};
            ch_helpers::copyToFixedBuffer(entry.user_uuid, user.get().uuid);
            ch_helpers::copyToFixedBuffer(entry.user_name, user.get().name);
            entry.is_logged_in = user.get().is_connected ? 1 : 0;
            entries.push_back(entry);
        }
        auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_SUBSCRIBED,
            StatusCode::STATUS_OK, entries.size() * sizeof(resp_user_t));
        _clientHandler.get().send(fd, response, entries.data());
    } else {
        const std::string& userUuid = _fdToUuid.at(fd);
        auto teams = _dataStore.get().getTeamsByUser(userUuid);
        std::vector<resp_team_t> entries;

        for (const auto& team : teams) {
            resp_team_t entry{};
            ch_helpers::copyToFixedBuffer(entry.uuid, team.uuid);
            ch_helpers::copyToFixedBuffer(entry.name, team.name);
            ch_helpers::copyToFixedBuffer(entry.description, team.description);
            entries.push_back(entry);
        }
        auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_SUBSCRIBED,
            StatusCode::STATUS_OK, entries.size() * sizeof(resp_team_t));
        _clientHandler.get().send(fd, response, entries.data());
    }
}

void CommandHandler::_handleUnsubscribe(int fd, const uint8_t* payload) {
    req_subscribe_t req{};
    std::memcpy(&req, payload, sizeof(req));

    std::string teamUuid = ch_helpers::toStdString(req.team_uuid);
    const std::string& userUuid = _fdToUuid.at(fd);
    if (!_dataStore.get().unsubscribeUserFromTeam(userUuid, teamUuid)) {
        auto response = _makeHeader(PacketType::PACKET_RESPONSE,
                                    CommandCode::CMD_UNSUBSCRIBE,
                                    StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }
    server_event_user_unsubscribed(teamUuid.c_str(), userUuid.c_str());

    auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_UNSUBSCRIBE,
                    StatusCode::STATUS_OK, 0);
    _clientHandler.get().send(fd, response, nullptr);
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
