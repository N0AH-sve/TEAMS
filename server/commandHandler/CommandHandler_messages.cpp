/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CMD_SEND and CMD_MESSAGES handlers
*/

#include <algorithm>
#include <cstring>
#include <ctime>
#include <vector>

#include "../clientHandler/ClientHandler.hpp"
#include "CommandHandler.hpp"
#include "CommandHandlerHelpers.hpp"
#include "DataStore.hpp"
#include "PrivateMessage.hpp"
#include "Protocol.hpp"

extern "C" {
#include "logging_server.h"
}

void CommandHandler::_handleSend(const int fd, const uint8_t* payload) {
    req_send_t request{};
    std::memcpy(&request, payload, sizeof(request));

    const std::string senderUuid = _fdToUuid.at(fd);
    const std::string receiverUuid =
        ch_helpers::toStdString(request.receiver_uuid);
    const std::string body = ch_helpers::toStdString(request.body);

    const auto receiverOpt = _dataStore.get().findUserById(receiverUuid);
    if (!receiverOpt.has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_SEND,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    PrivateMessage msg{};
    msg.sender_uuid = senderUuid;
    msg.receiver_uuid = receiverUuid;
    msg.body = body;
    msg.timestamp = std::time(nullptr);
    _dataStore.get().addPrivateMessage(msg);

    server_event_private_message_sended(senderUuid.c_str(),
                                        receiverUuid.c_str(), body.c_str());

    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_SEND,
                    StatusCode::STATUS_OK, 0);
    _clientHandler.get().send(fd, response, nullptr);

    for (const auto& [receiverFd, uuid] : _fdToUuid) {
        if (uuid == receiverUuid) {
            evt_message_received_t event{};
            ch_helpers::copyToFixedBuffer(event.sender_uuid, senderUuid);
            ch_helpers::copyToFixedBuffer(event.body, body);
            const auto eventHeader =
                _makeHeader(PacketType::PACKET_EVENT,
                            CommandCode::EVT_MESSAGE_RECEIVED,
                            StatusCode::STATUS_OK,
                            sizeof(evt_message_received_t));
            _clientHandler.get().send(receiverFd, eventHeader, &event);
            break;
        }
    }
}

void CommandHandler::_handleMessages(const int fd, const uint8_t* payload) {
    req_messages_t request{};
    std::memcpy(&request, payload, sizeof(request));

    const std::string targetUuid = ch_helpers::toStdString(request.user_uuid);

    const auto userOpt = _dataStore.get().findUserById(targetUuid);
    if (!userOpt.has_value()) {
        const auto response =
            _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_MESSAGES,
                        StatusCode::STATUS_ERROR_NOT_FOUND, 0);
        _clientHandler.get().send(fd, response, nullptr);
        return;
    }

    const std::string senderUuid = _fdToUuid.at(fd);
    auto msgs =
        _dataStore.get().getMessagesBetweenUsers(senderUuid, targetUuid);
    std::sort(msgs.begin(), msgs.end(),
              [](const PrivateMessage& a, const PrivateMessage& b) {
                  return a.timestamp < b.timestamp;
              });

    std::vector<resp_message_t> entries;
    entries.reserve(msgs.size());
    for (const auto& m : msgs) {
        resp_message_t entry{};
        ch_helpers::copyToFixedBuffer(entry.sender_uuid, m.sender_uuid);
        entry.timestamp = Socket::hostToNetwork64(static_cast<uint64_t>(m.timestamp));
        ch_helpers::copyToFixedBuffer(entry.body, m.body);
        entries.push_back(entry);
    }

    const auto payloadLength =
        static_cast<uint32_t>(entries.size() * sizeof(resp_message_t));
    const auto response =
        _makeHeader(PacketType::PACKET_RESPONSE, CommandCode::CMD_MESSAGES,
                    StatusCode::STATUS_OK, payloadLength);
    _clientHandler.get().send(fd, response,
                              entries.empty() ? nullptr : entries.data());
}
