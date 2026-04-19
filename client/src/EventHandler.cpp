/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** EventHandler
*/

#include "EventHandler.hpp"

#include <unistd.h>

#include <cstddef>
#include <cstdint>
#include <iostream>

#include "Protocol.hpp"

extern "C" {
#include "logging_client.h"
}
namespace client {

EventHandler::EventHandler() {
    _eventHandlers = {{CommandCode::EVT_USER_LOGGED_IN,
                       [this](const uint8_t* p) { _onUserLoggedIn(p); }},
                      {CommandCode::EVT_USER_LOGGED_OUT,
                       [this](const uint8_t* p) { _onUserLoggedOut(p); }},
                      {CommandCode::EVT_MESSAGE_RECEIVED,
                       [this](const uint8_t* p) { _onMessageReceived(p); }},
                      {CommandCode::EVT_TEAM_CREATED,
                       [this](const uint8_t* p) { _onTeamCreated(p); }},
                      {CommandCode::EVT_CHANNEL_CREATED,
                       [this](const uint8_t* p) { _onChannelCreated(p); }},
                      {CommandCode::EVT_THREAD_CREATED,
                       [this](const uint8_t* p) { _onThreadCreated(p); }},
                      {CommandCode::EVT_REPLY_CREATED,
                       [this](const uint8_t* p) { _onReplyCreated(p); }}};

    _responseHandlers = {
        {CommandCode::CMD_LOGIN,
         [this](const auto& h, const auto* p) { _onLoginResponse(h, p); }},
        {CommandCode::CMD_LOGOUT,
         [this](const auto& h, const auto*) { _onLogoutResponse(h); }},
        {CommandCode::CMD_USERS,
         [this](const auto& h, const auto* p) { _onUsersResponse(h, p); }},
        {CommandCode::CMD_USER,
         [this](const auto& h, const auto* p) { _onUserResponse(h, p); }},
        {CommandCode::CMD_SEND,
         [this](const auto& h, const auto*) { _onSendResponse(h); }},
        {CommandCode::CMD_MESSAGES,
         [this](const auto& h, const auto* p) { _onMessagesResponse(h, p); }},
        {CommandCode::CMD_SUBSCRIBE,
         [this](const auto& h, const auto* p) { _onSubscribeResponse(h, p); }},
        {CommandCode::CMD_SUBSCRIBED,
         [this](const auto& h, const auto* p) { _onSubscribedResponse(h, p); }},
        {CommandCode::CMD_UNSUBSCRIBE,
         [this](const auto& h, const auto* p) {
             _onUnsubscribeResponse(h, p);
         }},
        {CommandCode::CMD_CREATE_TEAM,
         [this](const auto& h, const auto* p) { _onCreateTeamResponse(h, p); }},
        {CommandCode::CMD_CREATE_CHANNEL,
         [this](const auto& h, const auto* p) {
             _onCreateChannelResponse(h, p);
         }},
        {CommandCode::CMD_CREATE_THREAD,
         [this](const auto& h, const auto* p) {
             _onCreateThreadResponse(h, p);
         }},
        {CommandCode::CMD_CREATE_REPLY,
         [this](const auto& h, const auto* p) {
             _onCreateReplyResponse(h, p);
         }},
        {CommandCode::CMD_LIST_TEAMS,
         [this](const auto& h, const auto* p) { _onListTeamsResponse(h, p); }},
        {CommandCode::CMD_LIST_CHANNELS,
         [this](const auto& h, const auto* p) {
             _onListChannelsResponse(h, p);
         }},
        {CommandCode::CMD_LIST_THREADS,
         [this](const auto& h, const auto* p) {
             _onListThreadsResponse(h, p);
         }},
        {CommandCode::CMD_LIST_REPLIES,
         [this](const auto& h, const auto* p) {
             _onListRepliesResponse(h, p);
         }},
        {CommandCode::CMD_INFO_USER,
         [this](const auto& h, const auto* p) { _onInfoUserResponse(h, p); }},
        {CommandCode::CMD_INFO_TEAM,
         [this](const auto& h, const auto* p) { _onInfoTeamResponse(h, p); }},
        {CommandCode::CMD_INFO_CHANNEL,
         [this](const auto& h, const auto* p) {
             _onInfoChannelResponse(h, p);
         }},
        {CommandCode::CMD_INFO_THREAD, [this](const auto& h, const auto* p) {
             _onInfoThreadResponse(h, p);
         }}};
}

void EventHandler::handle(const mtp_header_t& header, const uint8_t* payload) {
    const auto type = static_cast<PacketType>(header.packet_type);
    const auto cmd = static_cast<CommandCode>(header.command_code);

    if (type == PacketType::PACKET_EVENT) {
        auto it = _eventHandlers.find(cmd);
        if (it != _eventHandlers.end()) {
            it->second(payload);
        } else {
            std::cerr << "[WARN] Unknown event code: " << header.command_code
                      << "\n";
        }
        return;
    }
    if (type == PacketType::PACKET_RESPONSE) {
        _handleError(header, cmd);

        auto it = _responseHandlers.find(cmd);
        if (it != _responseHandlers.end()) {
            it->second(header, payload);
        } else {
            std::cerr << "[WARN] Unknown response code: " << header.command_code
                      << "\n";
        }
        return;
    }

    std::cerr << "[WARN] Unexpected packet type: "
              << static_cast<int>(header.packet_type) << "\n";
}

void EventHandler::_onUserLoggedIn(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const evt_user_status_t*>(payload);
    client_event_logged_in(evt.user_uuid, evt.user_name);
}

void EventHandler::_onUserLoggedOut(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const evt_user_status_t*>(payload);
    client_event_logged_out(evt.user_uuid, evt.user_name);
}

void EventHandler::_onMessageReceived(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const evt_message_received_t*>(payload);
    client_event_private_message_received(evt.sender_uuid, evt.body);
}

void EventHandler::_onTeamCreated(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const resp_team_t*>(payload);
    client_event_team_created(evt.uuid, evt.name, evt.description);
}

void EventHandler::_onChannelCreated(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const evt_channel_created_t*>(payload);
    client_event_channel_created(evt.uuid, evt.name, evt.description);
}

void EventHandler::_onThreadCreated(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const evt_thread_created_t*>(payload);
    const time_t ts =
        static_cast<time_t>(Socket::networkToHost64(evt.timestamp));
    client_event_thread_created(evt.uuid, evt.creator_uuid, ts, evt.title,
                                evt.body);
}

void EventHandler::_onReplyCreated(const uint8_t* payload) {
    if (payload == nullptr) {
        return;
    }
    const auto& evt = *reinterpret_cast<const evt_reply_created_t*>(payload);
    client_event_thread_reply_received(evt.team_uuid, evt.thread_uuid,
                                       evt.creator_uuid, evt.body);
}

void EventHandler::_onLoginResponse(const mtp_header_t& header,
                                    const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_login_t*>(payload);
    _userUuid = resp.user_uuid;
    client_event_logged_in(resp.user_uuid, resp.user_name);
}

void EventHandler::_onLogoutResponse(const mtp_header_t& header) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
}

void EventHandler::_onUsersResponse(const mtp_header_t& header,
                                    const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    const std::size_t count = header.payload_length / sizeof(resp_user_t);
    const auto* entries = reinterpret_cast<const resp_user_t*>(payload);
    for (std::size_t i = 0; i < count; ++i) {
        client_print_users(entries[i].user_uuid, entries[i].user_name,
                           entries[i].is_logged_in);
    }
}

void EventHandler::_onUserResponse(const mtp_header_t& header,
                                   const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_user_t*>(payload);
    client_print_user(resp.user_uuid, resp.user_name, resp.is_logged_in);
}

void EventHandler::_onSendResponse(const mtp_header_t& header) { (void)header; }

void EventHandler::_onMessagesResponse(const mtp_header_t& header,
                                       const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    const std::size_t count = header.payload_length / sizeof(resp_message_t);
    const auto* entries = reinterpret_cast<const resp_message_t*>(payload);
    for (std::size_t i = 0; i < count; ++i) {
        const auto ts =
            static_cast<time_t>(Socket::networkToHost64(entries[i].timestamp));
        client_private_message_print_messages(entries[i].sender_uuid, ts,
                                              entries[i].body);
    }
}

void EventHandler::_onSubscribeResponse(const mtp_header_t& header,
                                        const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_team_t*>(payload);
    client_print_subscribed(_userUuid.c_str(), resp.uuid);
}

void EventHandler::_onSubscribedResponse(const mtp_header_t& header,
                                         const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (header.payload_length == 0) {
        return;
    }
    if (header.payload_length % sizeof(resp_user_t) == 0 &&
        header.payload_length % sizeof(resp_team_t) != 0) {
        const std::size_t count = header.payload_length / sizeof(resp_user_t);
        const auto* entries = reinterpret_cast<const resp_user_t*>(payload);
        for (std::size_t i = 0; i < count; ++i) {
            client_print_users(entries[i].user_uuid, entries[i].user_name,
                               entries[i].is_logged_in);
        }
    } else {
        const std::size_t count = header.payload_length / sizeof(resp_team_t);
        const auto* entries = reinterpret_cast<const resp_team_t*>(payload);
        for (std::size_t i = 0; i < count; ++i) {
            client_print_teams(entries[i].uuid, entries[i].name,
                               entries[i].description);
        }
    }
}

void EventHandler::_onUnsubscribeResponse(const mtp_header_t& header,
                                          const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_team_t*>(payload);
    client_print_unsubscribed(_userUuid.c_str(), resp.uuid);
}

void EventHandler::_onCreateTeamResponse(const mtp_header_t& header,
                                         const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_team_t*>(payload);
    client_print_team_created(resp.uuid, resp.name, resp.description);
}

void EventHandler::_onCreateChannelResponse(const mtp_header_t& header,
                                            const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_channel_t*>(payload);
    client_print_channel_created(resp.uuid, resp.name, resp.description);
}

void EventHandler::_onCreateThreadResponse(const mtp_header_t& header,
                                           const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_thread_t*>(payload);
    const auto ts =
        static_cast<time_t>(Socket::networkToHost64(resp.timestamp));
    client_print_thread_created(resp.uuid, resp.creator_uuid, ts, resp.title,
                                resp.body);
}

void EventHandler::_onCreateReplyResponse(const mtp_header_t& header,
                                          const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_reply_t*>(payload);
    const auto ts =
        static_cast<time_t>(Socket::networkToHost64(resp.timestamp));
    client_print_reply_created(resp.thread_uuid, resp.creator_uuid, ts,
                               resp.body);
}

void EventHandler::_onListTeamsResponse(const mtp_header_t& header,
                                        const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    const std::size_t count = header.payload_length / sizeof(resp_team_t);
    const auto* entries = reinterpret_cast<const resp_team_t*>(payload);
    for (std::size_t i = 0; i < count; ++i) {
        client_print_teams(entries[i].uuid, entries[i].name,
                           entries[i].description);
    }
}

void EventHandler::_onListChannelsResponse(const mtp_header_t& header,
                                           const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    const std::size_t count = header.payload_length / sizeof(resp_channel_t);
    const auto* entries = reinterpret_cast<const resp_channel_t*>(payload);
    for (std::size_t i = 0; i < count; ++i) {
        client_team_print_channels(entries[i].uuid, entries[i].name,
                                   entries[i].description);
    }
}

void EventHandler::_onListThreadsResponse(const mtp_header_t& header,
                                          const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    const std::size_t count = header.payload_length / sizeof(resp_thread_t);
    const auto* entries = reinterpret_cast<const resp_thread_t*>(payload);
    for (std::size_t i = 0; i < count; ++i) {
        const auto ts =
            static_cast<time_t>(Socket::networkToHost64(entries[i].timestamp));
        client_channel_print_threads(entries[i].uuid, entries[i].creator_uuid,
                                     ts, entries[i].title, entries[i].body);
    }
}

void EventHandler::_onListRepliesResponse(const mtp_header_t& header,
                                          const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    const std::size_t count = header.payload_length / sizeof(resp_reply_t);
    const auto* entries = reinterpret_cast<const resp_reply_t*>(payload);
    for (std::size_t i = 0; i < count; ++i) {
        const auto ts =
            static_cast<time_t>(Socket::networkToHost64(entries[i].timestamp));
        client_thread_print_replies(entries[i].thread_uuid,
                                    entries[i].creator_uuid, ts,
                                    entries[i].body);
    }
}

void EventHandler::_onInfoUserResponse(const mtp_header_t& header,
                                       const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_login_t*>(payload);
    client_print_user(resp.user_uuid, resp.user_name, 1);
}

void EventHandler::_onInfoTeamResponse(const mtp_header_t& header,
                                       const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_team_t*>(payload);
    client_print_team(resp.uuid, resp.name, resp.description);
}

void EventHandler::_onInfoChannelResponse(const mtp_header_t& header,
                                          const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_channel_t*>(payload);
    client_print_channel(resp.uuid, resp.name, resp.description);
}

void EventHandler::_onInfoThreadResponse(const mtp_header_t& header,
                                         const uint8_t* payload) {
    if (static_cast<StatusCode>(header.status_code) != StatusCode::STATUS_OK) {
        return;
    }
    if (payload == nullptr) {
        return;
    }
    const auto& resp = *reinterpret_cast<const resp_thread_t*>(payload);
    const time_t ts =
        static_cast<time_t>(Socket::networkToHost64(resp.timestamp));
    client_print_thread(resp.uuid, resp.creator_uuid, ts, resp.title,
                        resp.body);
}

void EventHandler::_handleError(const mtp_header_t& header, CommandCode cmd) {
    const auto status = static_cast<StatusCode>(header.status_code);
    if (status == StatusCode::STATUS_OK) {
        return;
    }
    switch (status) {
        case StatusCode::STATUS_ERROR_NOT_FOUND:
            switch (cmd) {
                case CommandCode::CMD_USER:
                case CommandCode::CMD_SEND:
                case CommandCode::CMD_MESSAGES:
                    client_error_unknown_user("");
                    break;
                case CommandCode::CMD_SUBSCRIBE:
                case CommandCode::CMD_UNSUBSCRIBE:
                case CommandCode::CMD_SUBSCRIBED:
                case CommandCode::CMD_CREATE_CHANNEL:
                case CommandCode::CMD_CREATE_THREAD:
                case CommandCode::CMD_CREATE_REPLY:
                case CommandCode::CMD_LIST_CHANNELS:
                case CommandCode::CMD_LIST_THREADS:
                case CommandCode::CMD_LIST_REPLIES:
                case CommandCode::CMD_INFO_TEAM:
                    client_error_unknown_team("");
                    break;
                case CommandCode::CMD_INFO_CHANNEL:
                    client_error_unknown_channel("");
                    break;
                case CommandCode::CMD_INFO_THREAD:
                    client_error_unknown_thread("");
                    break;
                default:
                    client_error_unknown_team("");
                    break;
            }
            break;
        case StatusCode::STATUS_ERROR_NOT_LOGGED_IN:
        case StatusCode::STATUS_ERROR_ALREADY_LOGGED:
        case StatusCode::STATUS_ERROR_NOT_SUBSCRIBED:
        case StatusCode::STATUS_ERROR_UNAUTHORIZED:
            client_error_unauthorized();
            break;
        case StatusCode::STATUS_ERROR_ALREADY_EXISTS:
            client_error_already_exist();
            break;
        case StatusCode::STATUS_ERROR_UNKNOWN:
        case StatusCode::STATUS_ERROR_BAD_REQUEST:
        default:
            std::cerr << "[ERROR] Server returned status: "
                      << header.status_code << "\n";
            break;
    }
}

}  // namespace client
