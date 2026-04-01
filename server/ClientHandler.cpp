#include "ClientHandler.hpp"

#include <arpa/inet.h>
#include <unistd.h>

ClientHandler::ClientHandler(DataStore& store)
    : _commandHandler(store, *this) {}

void ClientHandler::onConnect(const int fd) { _buffers[fd] = ClientBuffer{}; }

void ClientHandler::onDisconnect(const int fd) { _buffers.erase(fd); }

void ClientHandler::onReadable(const int fd) {
    if (!_buffers.contains(fd)) {
        return;
    }
    uint8_t tmpBuffer[READ_BUFFER_SIZE];
    const ssize_t bytesRead = read(fd, tmpBuffer, READ_BUFFER_SIZE);

    if (bytesRead <= 0) {
        onDisconnect(fd);
        return;
    }

    auto& incomingBuffer = _buffers[fd].incoming;
    incomingBuffer.insert(incomingBuffer.end(), tmpBuffer,
                          tmpBuffer + bytesRead);

    while (_tryExtractPacket(fd));
}

WriteStatus ClientHandler::onWritable(const int fd) {
    if (!_buffers.contains(fd)) {
        return WriteStatus::ERROR;
    }
    auto& outgoingBuffer = _buffers[fd].outgoing;
    const ssize_t bytesWritten =
        write(fd, outgoingBuffer.data(), outgoingBuffer.size());

    if (bytesWritten < 0) {
        return WriteStatus::ERROR;
    }

    outgoingBuffer.erase(outgoingBuffer.begin(),
                         outgoingBuffer.begin() + bytesWritten);

    return outgoingBuffer.empty() ? WriteStatus::DONE : WriteStatus::PENDING;
}

void ClientHandler::send(const int fd, const mtp_header_t& header,
                         const void* payload) {
    if (!_buffers.contains(fd)) {
        return;
    }

    auto& outgoingBuffer = _buffers[fd].outgoing;
    const auto payloadLength = ntohl(header.payload_length);

    const auto serializedHeader = reinterpret_cast<const uint8_t*>(&header);
    outgoingBuffer.insert(outgoingBuffer.end(), serializedHeader,
                          serializedHeader + MTP_HEADER_LENGTH);

    if (payload == nullptr || payloadLength <= 0) {
        return;
    }
    const auto serializedPayload = static_cast<const uint8_t*>(payload);
    outgoingBuffer.insert(outgoingBuffer.end(), serializedPayload,
                          serializedPayload + payloadLength);
}

void ClientHandler::_processPacket(const int fd, const uint8_t* data) {
    const auto networkHeader = reinterpret_cast<const mtp_header_t*>(data);
    const auto hostHeader = networkToHostHeader(*networkHeader);
    const uint8_t* payload =
        hostHeader.payload_length == 0 ? nullptr : data + MTP_HEADER_LENGTH;

    _commandHandler.handle(fd, hostHeader, payload);
}

bool ClientHandler::_tryExtractPacket(const int fd) {
    if (!_buffers.contains(fd)) {
        return false;
    }
    auto& incomingBuffer = _buffers[fd].incoming;
    if (incomingBuffer.size() < MTP_HEADER_LENGTH) {
        return false;
    }

    const auto networkHeader =
        reinterpret_cast<const mtp_header_t*>(incomingBuffer.data());
    const auto hostHeader = networkToHostHeader(*networkHeader);
    if (const auto totalSize = MTP_HEADER_LENGTH + hostHeader.payload_length;
        incomingBuffer.size() >= totalSize) {
        const std::vector data(incomingBuffer.begin(),
                               incomingBuffer.begin() + totalSize);
        incomingBuffer.erase(incomingBuffer.begin(),
                             incomingBuffer.begin() + totalSize);
        _processPacket(fd, data.data());
        return true;
    }
    return false;
}
