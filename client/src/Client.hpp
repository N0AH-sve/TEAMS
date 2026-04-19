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
#include <vector>

#include "CommandDispatcher.hpp"
#include "CommandParser.hpp"
#include "Context.hpp"
#include "EventHandler.hpp"
#include "Protocol.hpp"
#include "Socket.hpp"

namespace client {

class Client {
  public:
    Client(const std::string& ip, uint16_t port);
    ~Client();

    void run();

  private:
    std::string _userUuid;
    Context _context;
    EventHandler _eventHandler;
    std::string _input;
    std::vector<uint8_t> _writeBuffer;
    std::map<std::string, std::function<void()>> _factory;
    CommandDispatcher _dispatcher;

    void _onSocketReadable();
    void _onStdinReadable();
    void _onSocketWritable();

    void _send(const mtp_header_t& header, const void* payload) const;

    bool _writeAll(const void* data, std::size_t len) const;

    Socket _socket;
};

}  // namespace client
