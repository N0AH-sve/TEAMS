#include <algorithm>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <ranges>
#include <string>
#include <vector>

#include "../clientHandler/ClientHandler.hpp"
#include "Channel.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"
#include "Reply.hpp"
#include "Socket.hpp"
#include "Team.hpp"
#include "Thread.hpp"

extern "C" {
#include "logging_server.h"
}

extern "C" {
#include "logging_server.h"
}

static resp_team_t _buildTeamPayload(const Team& team) {
    resp_team_t p{};
    ch_helpers::copyToFixedBuffer(p.uuid, team.uuid);
    ch_helpers::copyToFixedBuffer(p.name, team.name);
    ch_helpers::copyToFixedBuffer(p.description, team.description);
    return p;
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
    const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
    const auto respPayload = _buildTeamPayload(teamOpt->get());
    auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_SUBSCRIBE,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _clientHandler.get().send(fd, response, &respPayload);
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
    if (!_dataStore.get().findTeamById(teamUuid).has_value()) {
        auto response = _makeHeader(PacketType::PACKET_RESPONSE,
                                    CommandCode::CMD_UNSUBSCRIBE,
                                    StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }
    if (!_dataStore.get().unsubscribeUserFromTeam(userUuid, teamUuid)) {
        auto response = _makeHeader(PacketType::PACKET_RESPONSE,
                                    CommandCode::CMD_UNSUBSCRIBE,
                                    StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }
    server_event_user_unsubscribed(teamUuid.c_str(), userUuid.c_str());
    const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
    const auto respPayload = _buildTeamPayload(teamOpt->get());
    auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_UNSUBSCRIBE,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _clientHandler.get().send(fd, response, &respPayload);
}

void CommandHandler::_handleCreateTeam(const int fd, const uint8_t* payload) {
    if (payload == nullptr) {
        _sendError(fd, CommandCode::CMD_CREATE_TEAM,
                   StatusCode::STATUS_ERROR_BAD_REQUEST);
        return;
    }

    req_create_team_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string name = ch_helpers::toStdString(request.name);
    const std::string description =
        ch_helpers::toStdString(request.description);

    if (_dataStore.get().findTeamByName(name).has_value()) {
        _sendError(fd, CommandCode::CMD_CREATE_TEAM,
                   StatusCode::STATUS_ERROR_ALREADY_EXISTS);
        return;
    }

    const Team newTeam{.uuid = _generateUuid(),
                       .name = name,
                       .description = description,
                       .user_uuids = {},
                       .channel_uuids = {}};
    _dataStore.get().addTeam(newTeam);
    server_event_team_created(newTeam.uuid.c_str(), newTeam.name.c_str(),
                              _fdToUuid.at(fd).c_str());

    const auto respPayload = _buildTeamPayload(newTeam);
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_TEAM,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _clientHandler.get().send(fd, response, &respPayload);

    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_TEAM_CREATED,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _broadcastToLoggedIn(fd, eventHeader, &respPayload);
}

static resp_channel_t _buildChannelPayload(const Channel& channel) {
    resp_channel_t p{};
    ch_helpers::copyToFixedBuffer(p.uuid, channel.uuid);
    ch_helpers::copyToFixedBuffer(p.name, channel.name);
    ch_helpers::copyToFixedBuffer(p.description, channel.description);
    return p;
}

static evt_channel_created_t _buildChannelEvent(const Channel& channel) {
    evt_channel_created_t e{};
    ch_helpers::copyToFixedBuffer(e.team_uuid, channel.team_uuid);
    ch_helpers::copyToFixedBuffer(e.uuid, channel.uuid);
    ch_helpers::copyToFixedBuffer(e.name, channel.name);
    ch_helpers::copyToFixedBuffer(e.description, channel.description);
    return e;
}

void CommandHandler::_handleCreateChannel(const int fd,
                                          const uint8_t* payload) {
    if (payload == nullptr) {
        _sendError(fd, CommandCode::CMD_CREATE_CHANNEL,
                   StatusCode::STATUS_ERROR_BAD_REQUEST);
        return;
    }

    req_create_channel_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string name = ch_helpers::toStdString(request.name);
    const std::string description =
        ch_helpers::toStdString(request.description);

    if (!_dataStore.get().findTeamById(teamUuid).has_value()) {
        _sendError(fd, CommandCode::CMD_CREATE_CHANNEL,
                   StatusCode::STATUS_ERROR_NOT_FOUND);
        return;
    }
    if (!_requireSubscribed(fd, CommandCode::CMD_CREATE_CHANNEL, teamUuid)) {
        return;
    }
    if (_dataStore.get().findChannelByName(name, teamUuid).has_value()) {
        _sendError(fd, CommandCode::CMD_CREATE_CHANNEL,
                   StatusCode::STATUS_ERROR_ALREADY_EXISTS);
        return;
    }

    const Channel newChannel{.uuid = _generateUuid(),
                             .team_uuid = teamUuid,
                             .name = name,
                             .description = description,
                             .thread_uuids = {}};
    _dataStore.get().addChannel(newChannel);
    server_event_channel_created(teamUuid.c_str(), newChannel.uuid.c_str(),
                                 newChannel.name.c_str());

    const auto respPayload = _buildChannelPayload(newChannel);
    const auto response = _makeHeader(
        PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_CHANNEL,
        StatusCode::STATUS_OK, sizeof(resp_channel_t));
    _clientHandler.get().send(fd, response, &respPayload);

    const auto eventPayload = _buildChannelEvent(newChannel);
    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_CHANNEL_CREATED,
                    StatusCode::STATUS_OK, sizeof(evt_channel_created_t));
    _broadcastToTeamSubscribers(fd, teamUuid, eventHeader, &eventPayload);
}

static resp_thread_t _buildThreadPayload(const Thread& thread) {
    resp_thread_t p{};
    ch_helpers::copyToFixedBuffer(p.uuid, thread.uuid);
    ch_helpers::copyToFixedBuffer(p.creator_uuid, thread.creator_uuid);
    p.timestamp =
        Socket::hostToNetwork64(static_cast<uint64_t>(thread.timestamp));
    ch_helpers::copyToFixedBuffer(p.title, thread.title);
    ch_helpers::copyToFixedBuffer(p.body, thread.body);
    return p;
}

static evt_thread_created_t _buildThreadEvent(const Thread& thread,
                                              const std::string& teamUuid) {
    evt_thread_created_t e{};
    ch_helpers::copyToFixedBuffer(e.team_uuid, teamUuid);
    ch_helpers::copyToFixedBuffer(e.channel_uuid, thread.channel_uuid);
    ch_helpers::copyToFixedBuffer(e.uuid, thread.uuid);
    ch_helpers::copyToFixedBuffer(e.creator_uuid, thread.creator_uuid);
    e.timestamp =
        Socket::hostToNetwork64(static_cast<uint64_t>(thread.timestamp));
    ch_helpers::copyToFixedBuffer(e.title, thread.title);
    ch_helpers::copyToFixedBuffer(e.body, thread.body);
    return e;
}

void CommandHandler::_handleCreateThread(const int fd, const uint8_t* payload) {
    if (payload == nullptr) {
        _sendError(fd, CommandCode::CMD_CREATE_THREAD,
                   StatusCode::STATUS_ERROR_BAD_REQUEST);
        return;
    }

    req_create_thread_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string channelUuid =
        ch_helpers::toStdString(request.channel_uuid);
    const std::string title = ch_helpers::toStdString(request.title);
    const std::string body = ch_helpers::toStdString(request.body);

    if (!_dataStore.get().findTeamById(teamUuid).has_value()) {
        _sendError(fd, CommandCode::CMD_CREATE_THREAD,
                   StatusCode::STATUS_ERROR_NOT_FOUND);
        return;
    }
    if (!_dataStore.get().isChannelInTeam(channelUuid, teamUuid)) {
        _sendError(fd, CommandCode::CMD_CREATE_THREAD,
                   StatusCode::STATUS_ERROR_NOT_FOUND);
        return;
    }
    if (!_requireSubscribed(fd, CommandCode::CMD_CREATE_THREAD, teamUuid)) {
        return;
    }

    const auto threads = _dataStore.get().getThreadsByChannel(channelUuid);
    const bool titleExists = std::ranges::any_of(
        threads, [&title](const auto& t) { return t.get().title == title; });
    if (titleExists) {
        _sendError(fd, CommandCode::CMD_CREATE_THREAD,
                   StatusCode::STATUS_ERROR_ALREADY_EXISTS);
        return;
    }

    const Thread newThread{.uuid = _generateUuid(),
                           .channel_uuid = channelUuid,
                           .creator_uuid = _fdToUuid.at(fd),
                           .title = title,
                           .body = body,
                           .timestamp = time(nullptr),
                           .reply_ids = {}};
    _dataStore.get().addThread(newThread);
    server_event_thread_created(channelUuid.c_str(), newThread.uuid.c_str(),
                                newThread.creator_uuid.c_str(),
                                newThread.title.c_str(),
                                newThread.body.c_str());

    const auto respPayload = _buildThreadPayload(newThread);
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_THREAD,
                    StatusCode::STATUS_OK, sizeof(resp_thread_t));
    _clientHandler.get().send(fd, response, &respPayload);

    const auto eventPayload = _buildThreadEvent(newThread, teamUuid);
    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_THREAD_CREATED,
                    StatusCode::STATUS_OK, sizeof(evt_thread_created_t));
    _broadcastToTeamSubscribers(fd, teamUuid, eventHeader, &eventPayload);
}

static resp_reply_t _buildReplyPayload(const Reply& reply) {
    resp_reply_t p{};
    ch_helpers::copyToFixedBuffer(p.uuid, reply.uuid);
    ch_helpers::copyToFixedBuffer(p.thread_uuid, reply.thread_uuid);
    ch_helpers::copyToFixedBuffer(p.creator_uuid, reply.user_uuid);
    p.timestamp =
        Socket::hostToNetwork64(static_cast<uint64_t>(reply.timestamp));
    ch_helpers::copyToFixedBuffer(p.body, reply.body);
    return p;
}

static evt_reply_created_t _buildReplyEvent(const Reply& reply,
                                            const std::string& teamUuid,
                                            const std::string& channelUuid) {
    evt_reply_created_t e{};
    ch_helpers::copyToFixedBuffer(e.team_uuid, teamUuid);
    ch_helpers::copyToFixedBuffer(e.channel_uuid, channelUuid);
    ch_helpers::copyToFixedBuffer(e.thread_uuid, reply.thread_uuid);
    ch_helpers::copyToFixedBuffer(e.creator_uuid, reply.user_uuid);
    ch_helpers::copyToFixedBuffer(e.body, reply.body);
    return e;
}

void CommandHandler::_handleCreateReply(const int fd, const uint8_t* payload) {
    if (payload == nullptr) {
        _sendError(fd, CommandCode::CMD_CREATE_REPLY,
                   StatusCode::STATUS_ERROR_BAD_REQUEST);
        return;
    }

    req_create_reply_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string channelUuid =
        ch_helpers::toStdString(request.channel_uuid);
    const std::string threadUuid = ch_helpers::toStdString(request.thread_uuid);
    const std::string body = ch_helpers::toStdString(request.body);

    if (!_dataStore.get().findTeamById(teamUuid).has_value()) {
        _sendError(fd, CommandCode::CMD_CREATE_REPLY,
                   StatusCode::STATUS_ERROR_NOT_FOUND);
        return;
    }
    if (!_dataStore.get().isChannelInTeam(channelUuid, teamUuid)) {
        _sendError(fd, CommandCode::CMD_CREATE_REPLY,
                   StatusCode::STATUS_ERROR_NOT_FOUND);
        return;
    }
    const auto threadOpt = _dataStore.get().findThreadById(threadUuid);
    if (!threadOpt.has_value() ||
        threadOpt->get().channel_uuid != channelUuid) {
        _sendError(fd, CommandCode::CMD_CREATE_REPLY,
                   StatusCode::STATUS_ERROR_NOT_FOUND);
        return;
    }
    if (!_requireSubscribed(fd, CommandCode::CMD_CREATE_REPLY, teamUuid)) {
        return;
    }

    const Reply newReply{.uuid = _generateUuid(),
                         .thread_uuid = threadUuid,
                         .user_uuid = _fdToUuid.at(fd),
                         .body = body,
                         .timestamp = time(nullptr)};
    _dataStore.get().addReply(newReply.uuid, newReply);
    server_event_reply_created(threadUuid.c_str(), newReply.user_uuid.c_str(),
                               newReply.body.c_str());

    const auto respPayload = _buildReplyPayload(newReply);
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_CREATE_REPLY,
                    StatusCode::STATUS_OK, sizeof(resp_reply_t));
    _clientHandler.get().send(fd, response, &respPayload);

    const auto eventPayload = _buildReplyEvent(newReply, teamUuid, channelUuid);
    const auto eventHeader =
        _makeHeader(PacketType::PACKET_EVENT, CommandCode::EVT_REPLY_CREATED,
                    StatusCode::STATUS_OK, sizeof(evt_reply_created_t));
    _broadcastToTeamSubscribers(fd, teamUuid, eventHeader, &eventPayload);
}

void CommandHandler::_handleListTeams(const int fd) const {
    const auto& teams = _dataStore.get().getTeams();

    std::vector<resp_team_t> entries;
    entries.reserve(teams.size());

    for (const auto& team : teams | std::views::values) {
        resp_team_t entry{};
        ch_helpers::copyToFixedBuffer(entry.uuid, team.uuid);
        ch_helpers::copyToFixedBuffer(entry.name, team.name);
        ch_helpers::copyToFixedBuffer(entry.description, team.description);
        entries.push_back(entry);
    }

    const auto payloadLength =
        static_cast<uint32_t>(entries.size() * sizeof(resp_team_t));
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_TEAMS,
                    StatusCode::STATUS_OK, payloadLength);
    _clientHandler.get().send(fd, response,
                              entries.empty() ? nullptr : entries.data());
}

void CommandHandler::_handleListChannels(const int fd,
                                         const uint8_t* payload) const {
    req_list_channels_t request{};
    std::memcpy(&request, payload, sizeof(request));

    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    if (const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
        !teamOpt.has_value()) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_CHANNELS,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (const auto& userUuid = _fdToUuid.at(fd);
        !_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_CHANNELS,
            StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto channels = _dataStore.get().getChannelsByTeam(teamUuid);
    std::vector<resp_channel_t> entries;
    entries.reserve(channels.size());

    for (const auto& channelRef : channels) {
        const auto& channel = channelRef.get();
        resp_channel_t entry{};
        ch_helpers::copyToFixedBuffer(entry.uuid, channel.uuid);
        ch_helpers::copyToFixedBuffer(entry.name, channel.name);
        ch_helpers::copyToFixedBuffer(entry.description, channel.description);
        entries.push_back(entry);
    }

    const auto payloadLength =
        static_cast<uint32_t>(entries.size() * sizeof(resp_channel_t));
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_CHANNELS,
                    StatusCode::STATUS_OK, payloadLength);
    _clientHandler.get().send(fd, response,
                              entries.empty() ? nullptr : entries.data());
}

void CommandHandler::_handleListThreads(const int fd,
                                        const uint8_t* payload) const {
    req_list_threads_t request{};
    std::memcpy(&request, payload, sizeof(request));

    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string channelUuid =
        ch_helpers::toStdString(request.channel_uuid);
    if (const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
        !teamOpt.has_value()) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_THREADS,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (const auto& userUuid = _fdToUuid.at(fd);
        !_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_THREADS,
            StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto channelOpt = _dataStore.get().findChannelById(channelUuid);
    if (!channelOpt.has_value() || channelOpt->get().team_uuid != teamUuid) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_THREADS,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto threads = _dataStore.get().getThreadsByChannel(channelUuid);
    std::vector<resp_thread_t> entries;
    entries.reserve(threads.size());

    for (const auto& threadRef : threads) {
        const auto& thread = threadRef.get();
        resp_thread_t entry{};
        ch_helpers::copyToFixedBuffer(entry.uuid, thread.uuid);
        ch_helpers::copyToFixedBuffer(entry.creator_uuid, thread.creator_uuid);
        entry.timestamp =
            Socket::hostToNetwork64(static_cast<uint64_t>(thread.timestamp));
        ch_helpers::copyToFixedBuffer(entry.title, thread.title);
        ch_helpers::copyToFixedBuffer(entry.body, thread.body);
        entries.push_back(entry);
    }

    const auto payloadLength =
        static_cast<uint32_t>(entries.size() * sizeof(resp_thread_t));
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_THREADS,
                    StatusCode::STATUS_OK, payloadLength);
    _clientHandler.get().send(fd, response,
                              entries.empty() ? nullptr : entries.data());
}

void CommandHandler::_handleListReplies(const int fd,
                                        const uint8_t* payload) const {
    req_list_replies_t request{};
    std::memcpy(&request, payload, sizeof(request));

    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string channelUuid =
        ch_helpers::toStdString(request.channel_uuid);
    const std::string threadUuid = ch_helpers::toStdString(request.thread_uuid);

    if (const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
        !teamOpt.has_value()) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_REPLIES,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (const auto& userUuid = _fdToUuid.at(fd);
        !_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_REPLIES,
            StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto channelOpt = _dataStore.get().findChannelById(channelUuid);
    if (!channelOpt.has_value() || channelOpt->get().team_uuid != teamUuid) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_REPLIES,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto threadOpt = _dataStore.get().findThreadById(threadUuid);
    if (!threadOpt.has_value() ||
        threadOpt->get().channel_uuid != channelUuid) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_REPLIES,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto replies = _dataStore.get().getRepliesByThread(threadUuid);
    std::vector<resp_reply_t> entries;
    entries.reserve(replies.size());

    for (const auto& replyRef : replies) {
        entries.push_back(_buildReplyPayload(replyRef.get()));
    }

    const auto payloadLength =
        static_cast<uint32_t>(entries.size() * sizeof(resp_reply_t));
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_LIST_REPLIES,
                    StatusCode::STATUS_OK, payloadLength);
    _clientHandler.get().send(fd, response,
                              entries.empty() ? nullptr : entries.data());
}

void CommandHandler::_handleInfoTeam(const int fd,
                                     const uint8_t* payload) const {
    if (payload == nullptr) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_TEAM,
                        StatusCode::STATUS_ERROR_BAD_REQUEST, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    req_info_team_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);

    const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
    if (!teamOpt.has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_TEAM,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (const auto& userUuid = _fdToUuid.at(fd);
        !_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_TEAM,
                        StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto& team = teamOpt->get();
    resp_team_t info{};
    ch_helpers::copyToFixedBuffer(info.uuid, team.uuid);
    ch_helpers::copyToFixedBuffer(info.name, team.name);
    ch_helpers::copyToFixedBuffer(info.description, team.description);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_TEAM,
                    StatusCode::STATUS_OK, sizeof(resp_team_t));
    _clientHandler.get().send(fd, response, &info);
}

void CommandHandler::_handleInfoChannel(const int fd,
                                        const uint8_t* payload) const {
    if (payload == nullptr) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_CHANNEL,
            StatusCode::STATUS_ERROR_BAD_REQUEST, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    req_info_channel_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string channelUuid =
        ch_helpers::toStdString(request.channel_uuid);

    if (const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
        !teamOpt.has_value()) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_CHANNEL,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (const auto& userUuid = _fdToUuid.at(fd);
        !_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_CHANNEL,
            StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto channelOpt = _dataStore.get().findChannelById(channelUuid);
    if (!channelOpt.has_value() || channelOpt->get().team_uuid != teamUuid) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_CHANNEL,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto& channel = channelOpt->get();
    resp_channel_t info{};
    ch_helpers::copyToFixedBuffer(info.uuid, channel.uuid);
    ch_helpers::copyToFixedBuffer(info.name, channel.name);
    ch_helpers::copyToFixedBuffer(info.description, channel.description);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_CHANNEL,
                    StatusCode::STATUS_OK, sizeof(resp_channel_t));
    _clientHandler.get().send(fd, response, &info);
}

void CommandHandler::_handleInfoThread(const int fd,
                                       const uint8_t* payload) const {
    if (payload == nullptr) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_THREAD,
            StatusCode::STATUS_ERROR_BAD_REQUEST, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    req_info_thread_t request{};
    std::memcpy(&request, payload, sizeof(request));
    const std::string teamUuid = ch_helpers::toStdString(request.team_uuid);
    const std::string channelUuid =
        ch_helpers::toStdString(request.channel_uuid);
    const std::string threadUuid = ch_helpers::toStdString(request.thread_uuid);

    if (const auto teamOpt = _dataStore.get().findTeamById(teamUuid);
        !teamOpt.has_value()) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_THREAD,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    if (const auto& userUuid = _fdToUuid.at(fd);
        !_dataStore.get().isInTeam(userUuid, teamUuid)) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_THREAD,
            StatusCode::STATUS_ERROR_NOT_SUBSCRIBED, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto channelOpt = _dataStore.get().findChannelById(channelUuid);
    if (!channelOpt.has_value() || channelOpt->get().team_uuid != teamUuid) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_THREAD,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto threadOpt = _dataStore.get().findThreadById(threadUuid);
    if (!threadOpt.has_value() ||
        threadOpt->get().channel_uuid != channelUuid) {
        const auto response = _makeHeader(
            PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_THREAD,
            StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const auto& thread = threadOpt->get();
    resp_thread_t info{};
    ch_helpers::copyToFixedBuffer(info.uuid, thread.uuid);
    ch_helpers::copyToFixedBuffer(info.creator_uuid, thread.creator_uuid);
    info.timestamp =
        Socket::hostToNetwork64(static_cast<uint64_t>(thread.timestamp));
    ch_helpers::copyToFixedBuffer(info.title, thread.title);
    ch_helpers::copyToFixedBuffer(info.body, thread.body);

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_INFO_THREAD,
                    StatusCode::STATUS_OK, sizeof(resp_thread_t));
    _clientHandler.get().send(fd, response, &info);
}
