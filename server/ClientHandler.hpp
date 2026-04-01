#pragma once

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "PollManager.hpp"
#include "Protocol.hpp"

struct ClientBuffer {
    std::vector<uint8_t> incoming;
    std::vector<uint8_t> outgoing;
};

enum class WriteStatus { DONE, PENDING };

class ClientHandler {
  public:
    explicit ClientHandler(PollManager &poll);

    void onReadable(int fd);
    WriteStatus onWritable(int fd);

    void onDisconnect(int fd);
    void onConnect(int fd);

    void send(int fd, const mtp_header_t &header, const void *payload);

    void setPacketCallback(
        std::function<void(int, const mtp_header_t &, const uint8_t *)> cb);
    void setDisconnectCallback(std::function<void(int)> cb);

  private:
    std::unordered_map<int, ClientBuffer> _buffers;
    std::function<void(int, const mtp_header_t &, const uint8_t *)> _packetCb;
    std::function<void(int)> _disconnectCb;

    void _processPacket(int fd, std::vector<uint8_t> data);

    bool _tryExtractPacket(int fd);
};
