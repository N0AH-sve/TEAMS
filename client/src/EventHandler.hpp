/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** EventHandler
*/

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

#include "Protocol.hpp"

namespace client {

class EventHandler {
  public:
    EventHandler();
    void handle(const mtp_header_t& header, const uint8_t* payload);

    void setUserUuid(const std::string& uuid) { _userUuid = uuid; }
    const std::string& getUserUuid() const { return _userUuid; }

  private:
    using EventFunc = std::function<void(const uint8_t*)>;
    using ResponseFunc =
        std::function<void(const mtp_header_t&, const uint8_t*)>;

    std::unordered_map<CommandCode, EventFunc> _eventHandlers;
    std::unordered_map<CommandCode, ResponseFunc> _responseHandlers;

    std::string _userUuid;

    static void _onUserLoggedIn(const uint8_t* payload);
    static void _onUserLoggedOut(const uint8_t* payload);
    static void _onMessageReceived(const uint8_t* payload);
    static void _onTeamCreated(const uint8_t* payload);
    static void _onChannelCreated(const uint8_t* payload);
    static void _onThreadCreated(const uint8_t* payload);
    static void _onReplyCreated(const uint8_t* payload);

    void _onLoginResponse(const mtp_header_t& header, const uint8_t* payload);
    static void _onLogoutResponse(const mtp_header_t& header);
    static void _onUsersResponse(const mtp_header_t& header,
                                 const uint8_t* payload);
    static void _onUserResponse(const mtp_header_t& header,
                                const uint8_t* payload);
    static void _onSendResponse(const mtp_header_t& header);
    static void _onMessagesResponse(const mtp_header_t& header,
                                    const uint8_t* payload);
    void _onSubscribeResponse(const mtp_header_t& header,
                              const uint8_t* payload);
    static void _onSubscribedResponse(const mtp_header_t& header,
                                      const uint8_t* payload);
    void _onUnsubscribeResponse(const mtp_header_t& header,
                                const uint8_t* payload);
    static void _onCreateTeamResponse(const mtp_header_t& header,
                                      const uint8_t* payload);
    static void _onCreateChannelResponse(const mtp_header_t& header,
                                         const uint8_t* payload);
    static void _onCreateThreadResponse(const mtp_header_t& header,
                                        const uint8_t* payload);
    static void _onCreateReplyResponse(const mtp_header_t& header,
                                       const uint8_t* payload);
    static void _onListTeamsResponse(const mtp_header_t& header,
                                     const uint8_t* payload);
    static void _onListChannelsResponse(const mtp_header_t& header,
                                        const uint8_t* payload);
    static void _onListThreadsResponse(const mtp_header_t& header,
                                       const uint8_t* payload);
    static void _onListRepliesResponse(const mtp_header_t& header,
                                       const uint8_t* payload);
    static void _onInfoUserResponse(const mtp_header_t& header,
                                    const uint8_t* payload);
    static void _onInfoTeamResponse(const mtp_header_t& header,
                                    const uint8_t* payload);
    static void _onInfoChannelResponse(const mtp_header_t& header,
                                       const uint8_t* payload);
    static void _onInfoThreadResponse(const mtp_header_t& header,
                                      const uint8_t* payload);

    static void _handleError(const mtp_header_t& header, CommandCode cmd);
};

}  // namespace client
