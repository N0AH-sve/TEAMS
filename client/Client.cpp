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

#include "CommandHandler.hpp"

namespace client {

Client::Client(const std::string& ip, uint16_t port) {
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
    if (connect(_socketFd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) <
        0) {
        close(_socketFd);
        // throw std::runtime_error("Connection failed");
    }
    Context ctx;
    ctx.channel_uuid = INITIAL_STATE;
    ctx.team_uuid = INITIAL_STATE;
    ctx.thread_uuid = INITIAL_STATE;
    _context = ctx;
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

void Client::_onSocketReadable() {}

void Client::_onSocketWritable() {}

bool Client::_check_input() {
    if (_input[0] != '\"') {
        return false;
    }
    if (_input[_input.size() - 1] == '\"') {
        return false;
    }
    return true;
}

void Client::ClientContextFactory() {
    _factory["team_uuid"] = [this]() {
        _context.team_uuid = ACTIVE_STATE;
        _context.thread_uuid = INITIAL_STATE;
        _context.channel_uuid = INITIAL_STATE;
    };
    _factory["channel_uuid"] = [this]() {
        _context.channel_uuid = ACTIVE_STATE;
        _context.thread_uuid = INITIAL_STATE;
        _context.team_uuid = INITIAL_STATE;
    };
    _factory["thread_uuid"] = [this]() {
        _context.thread_uuid = ACTIVE_STATE;
        _context.channel_uuid = INITIAL_STATE;
        _context.team_uuid = INITIAL_STATE;

     };
}

void Client::clientContext(const std::string& ctxt) {
    if (_factory.count(ctxt)) {
        _factory[ctxt]();
    }
}

void Client::_handle_context() {
    // faire une mapp qui prend la string, et qui en fonction set dans la
}

void Client::_onStdinReadable() {
    std::getline(std::cin, _input);
    if (!_check_input()) return;
    if (strncmp(_input.c_str() + 1, "/use", 4) == 0) {
        //
        //_handle_context(_input.c_str() + 6);
    }
    auto result = CommandParser::parse(_input);
    _dispatcher.dispatch(result, _context);
}

void Client::_send(const mtp_header_t& header, const void* payload) {}

}  // namespace client
