#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>

#include "DataStore.hpp"
#include "Protocol.hpp"

class ClientHandler;

class CommandHandler {
  public:
    CommandHandler(DataStore& store, ClientHandler& handler);

    void handle(int fd, const mtp_header_t& header, const uint8_t* payload);
    void onDisconnect(int fd);

  private:
    using Handler = std::function<void(int fd, const mtp_header_t& header,
                                       const uint8_t* payload)>;

    std::reference_wrapper<DataStore> _dataStore;
    std::reference_wrapper<ClientHandler> _clientHandler;
    std::unordered_map<int, std::string> _fdToUuid;
    std::map<CommandCode, Handler> _handlers;

    void _initHandlers();

    static mtp_header_t _makeHeader(PacketType packetType, CommandCode command,
                                    StatusCode status, uint32_t payloadLength);
    bool _requireLoggedIn(int fd, CommandCode cmd);
    bool _requireSubscribed(int fd, CommandCode cmd,
                            const std::string& teamUuid);
    void _sendError(int fd, CommandCode cmd, StatusCode status);
    static std::string _generateUuid();
    void _broadcastToLoggedIn(int excludeFd, const mtp_header_t& header,
                              const void* payload);
    void _broadcastToTeamSubscribers(int excludeFd, const std::string& teamUuid,
                                     const mtp_header_t& header,
                                     const void* payload);
    void _doLogout(int fd, bool sendResponse);

    void _handleLogin(int fd, const mtp_header_t& header,
                      const uint8_t* payload);
    void _handleLogout(int fd);
    void _handleUsers(int fd);
    void _handleUser(int fd, const uint8_t* payload);
    void _handleSend(int fd, const uint8_t* payload);
    void _handleMessages(int fd, const uint8_t* payload);
    void _handleSubscribe(int fd, const uint8_t* payload);
    void _handleSubscribed(int fd, const mtp_header_t& header,
                           const uint8_t* payload);
    void _handleUnsubscribe(int fd, const uint8_t* payload);
    void _handleCreateTeam(int fd, const uint8_t* payload);
    void _handleCreateChannel(int fd, const uint8_t* payload);
    void _handleCreateThread(int fd, const uint8_t* payload);
    void _handleCreateReply(int fd, const uint8_t* payload);
    void _handleListTeams(int fd) const;
    void _handleListChannels(int fd, const uint8_t* payload) const;
    void _handleListThreads(int fd, const uint8_t* payload) const;
    void _handleListReplies(int fd, const uint8_t* payload) const;
    void _handleInfoUser(int fd);
    void _handleInfoTeam(int fd, const uint8_t* payload) const;
    void _handleInfoChannel(int fd, const uint8_t* payload) const;
    void _handleInfoThread(int fd, const uint8_t* payload) const;
};
