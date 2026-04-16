#include "ClientHandler.hpp"

#include <sys/types.h>
#include <unistd.h>

#include <span>
#include <utility>
#include <vector>

#include "../model/DataStore.hpp"
#include "Constants.hpp"
#include "Protocol.hpp"

ClientHandler::ClientHandler(DataStore& store)
    : _commandHandler(store, *this) {}

void ClientHandler::onConnect(Socket&& clientSocket) {
    if (!clientSocket.isValid()) {
        return;
    }
    const int fd = clientSocket.fd();
    ClientBuffer buffer;
    buffer.socket = std::move(clientSocket);
    _buffers[fd] = std::move(buffer);
}

void ClientHandler::onDisconnect(const int fd) {
    _commandHandler.onDisconnect(fd);
    _buffers.erase(fd);
}

ReadStatus ClientHandler::onReadable(const int fd) {
    if (!_buffers.contains(fd)) {
        return ReadStatus::DISCONNECT;
    }
    auto& incomingBuffer = _buffers[fd].incoming;
    const auto& socket = _buffers[fd].socket;

    const size_t oldSize = incomingBuffer.size();

    incomingBuffer.resize(oldSize + READ_BUFFER_SIZE);
    auto newSpace = std::span(incomingBuffer).subspan(oldSize);

    const ssize_t bytesRead = socket.read(newSpace.data(), newSpace.size());

    if (bytesRead <= 0) {
        incomingBuffer.resize(oldSize);
        return ReadStatus::DISCONNECT;
    }

    incomingBuffer.resize(oldSize + bytesRead);

    auto status = _tryExtractPacket(fd);
    while (status != ExtractStatus::NO_PACKET) {
        if (status == ExtractStatus::DISCONNECT) {
            return ReadStatus::DISCONNECT;
        }
        status = _tryExtractPacket(fd);
    }
    return ReadStatus::OK;
}

WriteStatus ClientHandler::onWritable(const int fd) {
    if (!_buffers.contains(fd)) {
        return WriteStatus::ERROR;
    }
    auto& outgoingBuffer = _buffers[fd].outgoing;
    if (outgoingBuffer.empty()) {
        return WriteStatus::DONE;
    }
    const auto& socket = _buffers[fd].socket;

    const ssize_t bytesWritten =
        socket.write(outgoingBuffer.data(), outgoingBuffer.size());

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
    const auto payloadLength = header.payload_length;

    const auto networkHeader = hostToNetworkHeader(header);
    const auto* const headerBytes =
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        reinterpret_cast<const uint8_t*>(&networkHeader);
    const std::span<const std::uint8_t, MTP_HEADER_LENGTH> headerSpan{
        headerBytes, MTP_HEADER_LENGTH};
    outgoingBuffer.insert(outgoingBuffer.end(), headerSpan.begin(),
                          headerSpan.end());

    if (payload == nullptr || payloadLength <= 0) {
        return;
    }
    const auto* const payloadBytes = static_cast<const uint8_t*>(payload);
    const std::span payloadSpan{payloadBytes, payloadLength};
    outgoingBuffer.insert(outgoingBuffer.end(), payloadSpan.begin(),
                          payloadSpan.end());
}

bool ClientHandler::hasPendingOutgoing(const int fd) const {
    const auto it = _buffers.find(fd);
    if (it == _buffers.end()) {
        return false;
    }
    return !it->second.outgoing.empty();
}

std::vector<int> ClientHandler::getClientFds() const {
    std::vector<int> fds;
    fds.reserve(_buffers.size());
    for (const auto& entry : _buffers) {
        fds.push_back(entry.first);
    }
    return fds;
}

void ClientHandler::_processPacket(const int fd, const uint8_t* data) {
    const auto* const networkHeader =
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        reinterpret_cast<const mtp_header_t*>(data);
    const auto hostHeader = networkToHostHeader(*networkHeader);
    const uint8_t* payload =

        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        hostHeader.payload_length == 0 ? nullptr : data + MTP_HEADER_LENGTH;

    _commandHandler.handle(fd, hostHeader, payload);
}

ClientHandler::ExtractStatus ClientHandler::_tryExtractPacket(const int fd) {
    if (!_buffers.contains(fd)) {
        return ExtractStatus::DISCONNECT;
    }
    auto& incomingBuffer = _buffers[fd].incoming;
    if (incomingBuffer.size() < MTP_HEADER_LENGTH) {
        return ExtractStatus::NO_PACKET;
    }

    const auto* const networkHeader =
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        reinterpret_cast<const mtp_header_t*>(incomingBuffer.data());
    const auto hostHeader = networkToHostHeader(*networkHeader);
    const auto payloadLength = hostHeader.payload_length;

    if (payloadLength > MTP_MAX_PAYLOAD_LENGTH) {
        return ExtractStatus::DISCONNECT;
    }
    if (const auto totalSize = MTP_HEADER_LENGTH + payloadLength;
        incomingBuffer.size() >= totalSize) {
        const std::vector data(incomingBuffer.begin(),
                               incomingBuffer.begin() + totalSize);
        incomingBuffer.erase(incomingBuffer.begin(),
                             incomingBuffer.begin() + totalSize);
        _processPacket(fd, data.data());
        return ExtractStatus::PACKET;
    }
    return ExtractStatus::NO_PACKET;
}
