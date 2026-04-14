#include "CommandHandler.hpp"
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
