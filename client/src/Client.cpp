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
#include <cstdio>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include "CommandParser.hpp"
#include "EventHandler.hpp"

namespace client {

Client::Client(const std::string& ip, uint16_t port)
    : _dispatcher(
          [this](const mtp_header_t& h, const void* p) { _send(h, p); }),
      _socket(Socket::createTcpIpv4()) {
    _socket.connect(ip, port);

    _context.team_uuid = std::string(INITIAL_STATE);
    _context.channel_uuid = std::string(INITIAL_STATE);
    _context.thread_uuid = std::string(INITIAL_STATE);
}

Client::~Client() {
    if (_socket.isValid()) {
        _socket.close();
    }
}

void Client::run() {
    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = _socket.fd();
    fds[1].events = POLLIN;

    while (true) {
        int const ret = ::poll(fds, 2, -1);
        if (ret == -1) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if ((fds[1].revents & POLLIN) != 0) {
            _onSocketReadable();
            std::fflush(stdout);
            if (!_socket.isValid()) {
                break;
            }
        }
        if ((fds[1].revents & (POLLHUP | POLLERR)) != 0) {
            break;
        }
        if ((fds[0].revents & POLLIN) != 0) {
            _onStdinReadable();
            if (!_socket.isValid()) {
                break;
            }
        }
    }
}

void Client::_onStdinReadable() {
    if (!std::getline(std::cin, _input)) {
        return;
    }
    if (strcmp(_input.c_str(), "/quit") == 0 ||
        strcmp(_input.c_str(), "/exit") == 0) {
        _socket.close();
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
            _socket.fd(), reinterpret_cast<uint8_t*>(&rawHeader) + totalRead,
            headerSize - totalRead, 0);
        if (n <= 0) {
            std::cout << "[INFO] Server disconnected.\n";
            _socket.close();
            return;
        }
        totalRead += static_cast<std::size_t>(n);
    }
    const mtp_header_t hostHeader = networkToHostHeader(rawHeader);
    if (hostHeader.signature != MTP_SIGNATURE) {
        std::cout << "[ERROR] Invalid MTP signature, closing connection.\n";
        _socket.close();
        return;
    }
    const uint32_t payloadLen = hostHeader.payload_length;
    if (payloadLen > MTP_MAX_PAYLOAD_LENGTH) {
        std::cout << "[ERROR] Payload too large (" << payloadLen
                  << "), closing.\n";
        _socket.close();
        return;
    }
    std::vector<uint8_t> payload(payloadLen);
    totalRead = 0;
    while (totalRead < payloadLen) {
        ssize_t const n = ::recv(_socket.fd(), payload.data() + totalRead,
                                 payloadLen - totalRead, 0);
        if (n <= 0) {
            std::cout << "[INFO] Server disconnected during payload read.\n";
            _socket.close();
            return;
        }
        totalRead += static_cast<std::size_t>(n);
    }
    EventHandler handler;
    handler.handle(hostHeader, payloadLen > 0 ? payload.data() : nullptr);
}

bool Client::_writeAll(const void* data, std::size_t len) const {
    const auto* ptr = static_cast<const uint8_t*>(data);
    std::size_t remaining = len;

    while (remaining > 0) {
        ssize_t const sent = ::send(_socket.fd(), ptr, remaining, MSG_NOSIGNAL);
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
    if (_socket.fd() == -1) {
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
