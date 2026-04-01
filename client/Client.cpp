/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Client
*/

#include <arpa/inet.h>
#include <unistd.h>
#include "Client.hpp"

#include <sys/socket.h>
#include <unistd.h>

#include <iostream>

namespace client {

Client::Client(const std::string& ip, uint16_t port) {
    _socketFd = socket(AF_INET, SOCK_STREAM, 0);
    if (_socketFd == -1) {
        //throw std::err("Failed to create socket");
    }

    struct sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr) <= 0) {
        close(_socketFd);
        // throw std::erreu("Invalid address");
    }
    if (connect(_socketFd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        close(_socketFd);
        //throw std::runtime_error("Connection failed");
    }
    Context ctx;
    ctx.channel_uuid = INITIAL_STATE;
    ctx.team_uuid = INITIAL_STATE;
    ctx.thread_uuid = INITIAL_STATE;
    _context = ctx;
}

void Client::run() {
}

void Client::_onSocketReadable() {}

void Client::_onSocketWritable() {}

void Client::_onStdinReadable() {}

void Client::_send(const mtp_header_t& header, const void* payload) {}

}  // namespace client
