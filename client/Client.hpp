/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Client
*/

#pragma once
#include <cstdint>
#include <string>

#include "Context.hpp"
#include "Protocol.hpp"

namespace client {

class Client {
  public:
    Client(const std::string &ip, uint16_t port);
    ~Client();

    void run();

  private:
    int _socketFd{};
    std::string _userUuid;
    Context _context;

    void _onSocketReadable();
    void _onStdinReadable();
    void _onSocketWritable();

    void _send(const mtp_header_t &header, const void *payload);
};

}  // namespace client
