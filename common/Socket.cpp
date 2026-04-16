#include "Socket.hpp"

#include <arpa/inet.h>
#include <endian.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

Socket::Socket(const int fd) : _fd(fd) {}

Socket::~Socket() { close(); }

Socket::Socket(Socket&& other) noexcept : _fd(other.release()) {}

Socket& Socket::operator=(Socket&& other) noexcept {
    if (this != &other) {
        close();
        _fd = other.release();
    }
    return *this;
}

int Socket::fd() const { return _fd; }

bool Socket::isValid() const { return _fd != -1; }

void Socket::close() {
    if (_fd != -1) {
        ::close(_fd);
        _fd = -1;
    }
}

int Socket::release() {
    const int rawFd = _fd;
    _fd = -1;
    return rawFd;
}

Socket Socket::createTcpIpv4() {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        throw makeError("Socket creation failed");
    }
    return Socket(fd);
}

void Socket::connect(const std::string& ip, uint16_t port) const {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0) {
        throw makeError("Invalid IP address");
    }

    if (::connect(_fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) <
        0) {
        throw makeError(std::strerror(errno));
    }
}

void Socket::setAddressForReuse(const bool enabled) const {
    const int opt = enabled ? 1 : 0;
    if (setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        throw makeError("setting address for reuse failed");
    }
}

void Socket::bind(const sockaddr_in& address) const {
    if (::bind(_fd, reinterpret_cast<const sockaddr*>(&address),
               sizeof(address)) == -1) {
        throw makeError("Bind failed");
    }
}

void Socket::listen(const int backlog) const {
    if (::listen(_fd, backlog) == -1) {
        throw makeError("Listen failed");
    }
}

Socket Socket::accept(sockaddr_in* peerAddress) const {
    sockaddr_in localPeerAddress{};
    socklen_t len = sizeof(localPeerAddress);

    sockaddr_in* outAddr =
        peerAddress != nullptr ? peerAddress : &localPeerAddress;
    const int clientFd =
        ::accept(_fd, reinterpret_cast<sockaddr*>(outAddr), &len);
    if (clientFd == -1) {
        throw makeError("Accept failed");
    }
    return Socket(clientFd);
}

sockaddr_in Socket::getSockName() const {
    sockaddr_in address{};
    socklen_t len = sizeof(address);
    if (getsockname(_fd, reinterpret_cast<sockaddr*>(&address), &len) == -1) {
        throw makeError("getsockname failed");
    }
    return address;
}

ssize_t Socket::read(void* buffer, const std::size_t length) const {
    return ::read(_fd, buffer, length);
}

ssize_t Socket::write(const void* buffer, const std::size_t length) const {
    return ::write(_fd, buffer, length);
}

void Socket::writeAll(const void* buffer, std::size_t length) const {
    const auto* ptr = static_cast<const char*>(buffer);
    while (length > 0) {
        const ssize_t written = write(ptr, length);
        if (written <= 0) {
            throw makeError("Write failed");
        }
        ptr += written;
        length -= static_cast<std::size_t>(written);
    }
}

uint16_t Socket::hostToNetwork16(const uint16_t value) { return htons(value); }

uint16_t Socket::networkToHost16(const uint16_t value) { return ntohs(value); }

uint32_t Socket::hostToNetwork32(const uint32_t value) { return htonl(value); }

uint32_t Socket::networkToHost32(const uint32_t value) { return ntohl(value); }

uint64_t Socket::hostToNetwork64(const uint64_t value) { return htobe64(value); }

uint64_t Socket::networkToHost64(const uint64_t value) { return be64toh(value); }

bool Socket::parseIpv4(const std::string& ip, in_addr& outAddress) {
    return inet_pton(AF_INET, ip.c_str(), &outAddress) == 1;
}

std::runtime_error Socket::makeError(const std::string& message) {
    return std::runtime_error(message + ": " +
                              std::string(std::strerror(errno)));
}
