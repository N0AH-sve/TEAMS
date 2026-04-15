#pragma once

#include <cstdint>

#include "Protocol.hpp"

namespace client {
class EventReceiver {
  public:
    void handle(const mtp_header_t& header, const uint8_t* payload) { return; };

  private:
    void _onUserLoggedIn(const mtp_header_t& header, const uint8_t* payload);
    void _onUserLoggedOut(const mtp_header_t& header, const uint8_t* payload);
    void _onMessageReceived(const mtp_header_t& header, const uint8_t* payload);
    void _onTeamCreated(const mtp_header_t& header, const uint8_t* payload);
    void _onChannelCreated(const mtp_header_t& header, const uint8_t* payload);
    void _onThreadCreated(const mtp_header_t& header, const uint8_t* payload);
    void _onReplyCreated(const mtp_header_t& header, const uint8_t* payload);

    void _onLoginResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onUsersResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onUserResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onTeamsResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onChannelsResponse(const mtp_header_t& header,
                             const uint8_t* payload);
    void _onThreadsResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onRepliesResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onMessagesResponse(const mtp_header_t& header,
                             const uint8_t* payload);
    void _onCreateResponse(const mtp_header_t& header, const uint8_t* payload);
    void _onSubscribeResponse(const mtp_header_t& header,
                              const uint8_t* payload);
    void _onUnsubscribeResponse(const mtp_header_t& header,
                                const uint8_t* payload);

    void _onError(const mtp_header_t& header, const uint8_t* payload);
};
}  // namespace client
