#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "../commandHandler/CommandHandler.hpp"
#include "Protocol.hpp"
#include "Socket.hpp"

class DataStore;

struct ClientBuffer {
    Socket socket;
    std::vector<uint8_t> incoming;
    std::vector<uint8_t> outgoing;
};

enum class WriteStatus : uint8_t { DONE, PENDING, ERROR };

class ClientHandler {
  public:
    explicit ClientHandler(DataStore& store);

    void onReadable(int fd);
    WriteStatus onWritable(int fd);

    void onDisconnect(int fd);
    void onConnect(int fd);

    void send(int fd, const mtp_header_t& header, const void* payload);

  private:
    static constexpr std::size_t READ_BUFFER_SIZE = 4096;

    std::unordered_map<int, ClientBuffer> _buffers;
    CommandHandler _commandHandler;

    void _processPacket(int fd, const uint8_t* data);

    bool _tryExtractPacket(int fd);
};
