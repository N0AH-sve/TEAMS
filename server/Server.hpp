#pragma once

#include <csignal>

#include "Socket.hpp"
#include "clientHandler/ClientHandler.hpp"
#include "pollManager/PollManager.hpp"
#include "saveManager/SaveManager.hpp"

class Server {
  public:
    explicit Server(uint16_t port);

    void run();
    void stop() const;

  private:
    static constexpr auto SOCKET_QUEUE_SIZE = 128;

    static volatile std::sig_atomic_t _isRunning;

    Socket _socket;
    sockaddr_in _address{};
    uint16_t _port;

    PollManager _pollManager;
    DataStore _store;
    SaveManager _save;
    ClientHandler _clientHandler;

    static void signalHandler(int signal);

    void acceptNewClient();
    void disconnectClient(int fd);
    void syncClientPollEvents();
};
