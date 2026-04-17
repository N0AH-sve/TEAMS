#include <cstring>
#include <ranges>
#include <vector>

#include "../clientHandler/ClientHandler.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"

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
        const auto& reply = replyRef.get();
        resp_reply_t entry{};
        ch_helpers::copyToFixedBuffer(entry.uuid, reply.uuid);
        ch_helpers::copyToFixedBuffer(entry.creator_uuid, reply.user_uuid);
        entry.timestamp =
            Socket::hostToNetwork64(static_cast<uint64_t>(reply.timestamp));
        ch_helpers::copyToFixedBuffer(entry.body, reply.body);
        entries.push_back(entry);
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
