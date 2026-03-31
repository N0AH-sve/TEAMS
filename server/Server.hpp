#pragma once

#include <cstdint>

#include "PollManager.hpp"
#include "SaveManager.hpp"

class Server {
  public:
    explicit Server(uint16_t port);

    void run();

  private:
    int _listen_fd;
    uint16_t _port;
    PollManager _pollManager;
    DataStore _store;
    SaveManager _save;
};
