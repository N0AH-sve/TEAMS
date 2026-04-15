#include "CommandHandler.hpp"
#include "Protocol.hpp"

void CommandHandler::_handleUsers(const int fd) { (void)fd; }

void CommandHandler::_handleUser(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleSend(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleMessages(const int fd, const uint8_t* payload) {
    (void)fd;
    (void)payload;
}

void CommandHandler::_handleInfoUser(const int fd) { (void)fd; }
