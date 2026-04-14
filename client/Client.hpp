/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** Client
*/

#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "CommandHandler.hpp"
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
    std::string _input;

    bool _check_input();
    void _handle_context();

    void _onSocketReadable();
    void _onStdinReadable();
    void _onSocketWritable();

    void _send(const mtp_header_t &header, const void *payload);

    void ClientContextFactory();
    void clientContext(const std::string &ctxt);
    std::map<std::string, std::function<void()>> _factory;
    CommandDispatcher _dispatcher;
};

}  // namespace client
