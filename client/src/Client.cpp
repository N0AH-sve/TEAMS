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

#include <cerrno>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include "CommandParser.hpp"
#include "EventHandler.hpp"

namespace client {

Client::Client(const std::string& ip, uint16_t port)
    : _socketFd(::socket(AF_INET, SOCK_STREAM, 0)),
      _dispatcher(
          [this](const mtp_header_t& h, const void* p) { _send(h, p); }) {
    if (_socketFd == -1) {
        throw std::runtime_error(std::string("socket() failed: ") +
                                 std::strerror(errno));
    }

    struct sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    if (::inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr) <= 0) {
        ::close(_socketFd);
        // throw std::runtime_error("inet_pton() failed: invalid address: " +
        // ip);
    }
    if (::connect(_socketFd, reinterpret_cast<struct sockaddr*>(&serverAddr),
                  sizeof(serverAddr)) < 0) {
        ::close(_socketFd);
        // throw std::runtime_error(std::string("connect() failed: ") +
        std::strerror(errno);
    }

    _context.team_uuid = std::string(INITIAL_STATE);
    _context.channel_uuid = std::string(INITIAL_STATE);
    _context.thread_uuid = std::string(INITIAL_STATE);
}

Client::~Client() {
    if (_socketFd != -1) {
        ::close(_socketFd);
    }
}

void Client::run() {
    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = _socketFd;
    fds[1].events = POLLIN;

    while (true) {
        int const ret = ::poll(fds, 2, -1);
        if (ret == -1) {
            if (errno == EINTR) {
                continue;
            }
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

void Client::_onStdinReadable() {
    if (!std::getline(std::cin, _input)) {
        _socketFd = -1;
        return;
    }
    const auto result = CommandParser::parse(_input);
    _dispatcher.dispatch(result, _context);
}

void Client::_onSocketReadable() {
    mtp_header_t rawHeader{};
    std::size_t totalRead = 0;
    const std::size_t headerSize = sizeof(rawHeader);
    while (totalRead < headerSize) {
        ssize_t const n = ::recv(
            _socketFd, reinterpret_cast<uint8_t*>(&rawHeader) + totalRead,
            headerSize - totalRead, 0);
        if (n <= 0) {
            std::cout << "[INFO] Server disconnected.\n";
            _socketFd = -1;
            return;
        }
        totalRead += static_cast<std::size_t>(n);
    }
    const mtp_header_t hostHeader = networkToHostHeader(rawHeader);
    if (hostHeader.signature != MTP_SIGNATURE) {
        std::cout << "[ERROR] Invalid MTP signature, closing connection.\n";
        ::close(_socketFd);
        _socketFd = -1;
        return;
    }
    const uint32_t payloadLen = hostHeader.payload_length;
    if (payloadLen > MTP_MAX_PAYLOAD_LENGTH) {
        std::cout << "[ERROR] Payload too large (" << payloadLen
                  << "), closing.\n";
        ::close(_socketFd);
        _socketFd = -1;
        return;
    }
    std::vector<uint8_t> payload(payloadLen);
    totalRead = 0;
    while (totalRead < payloadLen) {
        ssize_t const n = ::recv(_socketFd, payload.data() + totalRead,
                                 payloadLen - totalRead, 0);
        if (n <= 0) {
            std::cout << "[INFO] Server disconnected during payload read.\n";
            _socketFd = -1;
            return;
        }
        totalRead += static_cast<std::size_t>(n);
    }
    EventReceiver handler;
    handler.handle(hostHeader, payloadLen > 0 ? payload.data() : nullptr);
}

bool Client::_writeAll(const void* data, std::size_t len) const {
    const auto* ptr = static_cast<const uint8_t*>(data);
    std::size_t remaining = len;

    while (remaining > 0) {
        ssize_t const sent = ::send(_socketFd, ptr, remaining, MSG_NOSIGNAL);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cout << "[ERROR] send() failed: " << std::strerror(errno)
                      << "\n";
            return false;
        }
        if (sent == 0) {
            return false;
        }
        ptr += sent;
        remaining -= static_cast<std::size_t>(sent);
    }
    return true;
}

void Client::_send(const mtp_header_t& header, const void* payload) const {
    if (_socketFd == -1) {
        return;
    }
    if (!_writeAll(&header, sizeof(header))) {
        std::cout << "[ERROR] Failed to send header.\n";
        return;
    }
    const uint32_t len = ntohl(header.payload_length);
    if (payload != nullptr && len > 0) {
        if (!_writeAll(payload, len)) {
            std::cout << "[ERROR] Failed to send payload.\n";
        }
    }
}

}  // namespace client
