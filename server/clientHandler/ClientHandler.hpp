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
enum class ReadStatus : uint8_t { OK, DISCONNECT };

class ClientHandler {
  public:
    explicit ClientHandler(DataStore& store);

    ReadStatus onReadable(int fd);
    WriteStatus onWritable(int fd);

    void onDisconnect(int fd);
    void onConnect(Socket&& clientSocket);

    void send(int fd, const mtp_header_t& header, const void* payload);

    [[nodiscard]] bool hasPendingOutgoing(int fd) const;
    [[nodiscard]] std::vector<int> getClientFds() const;

  private:
    enum class ExtractStatus : uint8_t { NO_PACKET, PACKET, DISCONNECT };

    static constexpr std::size_t READ_BUFFER_SIZE = 4096;

    std::unordered_map<int, ClientBuffer> _buffers;
    CommandHandler _commandHandler;

    void _processPacket(int fd, const uint8_t* data);

    ExtractStatus _tryExtractPacket(int fd);
};
