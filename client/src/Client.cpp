/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Client
*/

#include "Client.hpp"

#include <arpa/inet.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>

#include "CommandParser.hpp"
#include "EventHandler.hpp"

namespace client {

Client::Client(const std::string& ip, uint16_t port)
    : _dispatcher(
          [this](const mtp_header_t& h, const void* p) { _send(h, p); }) {
    {
        _socketFd = socket(AF_INET, SOCK_STREAM, 0);
        if (_socketFd == -1) {
            // throw std::err("Failed to create socket");
        }

        struct sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);

        if (inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr) <= 0) {
            close(_socketFd);
            // throw std::erreu("Invalid address");
        }
        if (connect(_socketFd, (struct sockaddr*)&serverAddr,
                    sizeof(serverAddr)) < 0) {
            close(_socketFd);
            // throw std::runtime_error("Connection failed");
        }
        Context ctx;
        ctx.channel_uuid = INITIAL_STATE;
        ctx.team_uuid = INITIAL_STATE;
        ctx.thread_uuid = INITIAL_STATE;
        _context = ctx;
    }
}

Client::~Client() { close(_socketFd); }

void Client::run() {
    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = _socketFd;
    fds[1].events = POLLIN;

    while (true) {
        int const ret = poll(fds, 2, -1);
        if (ret == -1) {
            break;
        }
        if ((fds[0].revents & POLLIN) != 0) {
            _onStdinReadable();
        }
        if ((fds[1].revents & POLLIN) != 0) {
            _onSocketReadable();
        }
        if ((fds[1].revents & (POLLHUP | POLLERR)) != 0) {
            break;
        }
    }
}

void Client::_onSocketReadable() const {
    mtp_header_t header{};
    ssize_t const bytesRead = recv(_socketFd, &header, sizeof(header), 0);
    if (bytesRead <= 0) {
        return;
    }
    const uint32_t payloadSize = ntohl(header.payload_length);
    std::vector<uint8_t> payload(payloadSize);
    if (payloadSize > 0) {
        recv(_socketFd, payload.data(), payloadSize, 0);
    }
    EventReceiver handler;
    handler.handle(header, payload.data());
}

void Client::_onSocketWritable() {}

void Client::_onStdinReadable() {
    std::getline(std::cin, _input);

    const auto result = CommandParser::parse(_input);
    _dispatcher.dispatch(result, _context);
}

void Client::_send(const mtp_header_t& header, const void* payload) const {
    if (send(_socketFd, &header, sizeof(header), 0) < 0) {
        std::cout << "[ERROR] send header failed\n";
        return;
    }
    uint32_t const len = ntohl(header.payload_length);
    if (payload != nullptr && len > 0) {
        if (send(_socketFd, payload, len, 0) < 0) {
            std::cout << "[ERROR] send payload failed\n";
        }
    }
}

}  // namespace client
