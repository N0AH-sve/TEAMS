#pragma once

#include "ClientHandler.hpp"
#include "DataStore.hpp"

class CommandHandler {
  public:
    CommandHandler(DataStore &store, ClientHandler &handler);

    void handle(int fd, const mtp_header_t &header, const uint8_t *payload);

  private:
    DataStore &_dataStore;
    ClientHandler &_clientHandler;

    void _handleLogin(int fd, const uint8_t *payload);
    void _handleLogout(int fd);
    void _handleUsers(int fd);
    void _handleUser(int fd, const uint8_t *payload);
    void _handleSend(int fd, const uint8_t *payload);
    void _handleMessages(int fd, const uint8_t *payload);
    void _handleSubscribe(int fd, const uint8_t *payload);
    void _handleSubscribed(int fd, const mtp_header_t &header,
                           const uint8_t *payload);
    void _handleUnsubscribe(int fd, const uint8_t *payload);
    void _handleCreateTeam(int fd, const uint8_t *payload);
    void _handleCreateChannel(int fd, const uint8_t *payload);
    void _handleCreateThread(int fd, const uint8_t *payload);
    void _handleCreateReply(int fd, const uint8_t *payload);
    void _handleListTeams(int fd);
    void _handleListChannels(int fd, const uint8_t *payload);
    void _handleListThreads(int fd, const uint8_t *payload);
    void _handleListReplies(int fd, const uint8_t *payload);
    void _handleInfoUser(int fd);
    void _handleInfoTeam(int fd, const uint8_t *payload);
    void _handleInfoChannel(int fd, const uint8_t *payload);
    void _handleInfoThread(int fd, const uint8_t *payload);
};
