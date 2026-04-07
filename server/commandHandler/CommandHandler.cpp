#include "../CommandHandler.hpp"

#include <cstdint>

#include "../clientHandler/ClientHandler.hpp"
#include "DataStore.hpp"
#include "Protocol.hpp"

CommandHandler::CommandHandler(DataStore& store, ClientHandler& handler)
    : _dataStore(store), _clientHandler(handler) {}

void CommandHandler::handle(const int fd, const mtp_header_t& header,
                            const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)header;
    (void)payload;
}

void CommandHandler::_handleLogin(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleLogout(const int fd) {
    (void)this;
    (void)fd;
}

void CommandHandler::_handleUsers(const int fd) {
    (void)this;
    (void)fd;
}

void CommandHandler::_handleUser(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSend(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleMessages(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSubscribe(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSubscribed(const int fd, const mtp_header_t& header,
                                       const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)header;
    (void)payload;
}

void CommandHandler::_handleUnsubscribe(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateTeam(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateChannel(const int fd,
                                          const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateThread(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleCreateReply(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListTeams(const int fd) {
    (void)this;
    (void)fd;
}

void CommandHandler::_handleListChannels(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListThreads(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleListReplies(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoUser(const int fd) {
    (void)this;
    (void)fd;
}

void CommandHandler::_handleInfoTeam(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoChannel(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoThread(const int fd, const uint8_t* payload) {
    (void)this;
    (void)fd;
    (void)payload;
}
