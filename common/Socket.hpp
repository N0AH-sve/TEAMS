#pragma once

#include <netinet/in.h>

#include <stdexcept>
#include <string>

class Socket {
    int _fd = -1;

  public:
    Socket() = default;
    explicit Socket(int fd);
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    [[nodiscard]] int fd() const;
    [[nodiscard]] bool isValid() const;

    void close();
    [[nodiscard]] int release();

    static Socket createTcpIpv4();

    void connect(const std::string& ip, uint16_t port) const;
    void setAddressForReuse(bool enabled) const;
    void bind(const sockaddr_in& address) const;
    void listen(int backlog) const;
    [[nodiscard]] Socket accept(sockaddr_in* peerAddress = nullptr) const;
    [[nodiscard]] sockaddr_in getSockName() const;

    [[nodiscard]] ssize_t read(void* buffer, std::size_t length) const;
    [[nodiscard]] ssize_t write(const void* buffer, std::size_t length) const;
    void writeAll(const void* buffer, std::size_t length) const;

    static uint16_t hostToNetwork16(uint16_t value);
    static uint16_t networkToHost16(uint16_t value);
    static uint32_t hostToNetwork32(uint32_t value);
    static uint32_t networkToHost32(uint32_t value);
    static uint64_t hostToNetwork64(uint64_t value);
    static uint64_t networkToHost64(uint64_t value);
    static bool parseIpv4(const std::string& ip, in_addr& outAddress);

  private:
    [[nodiscard]] static std::runtime_error makeError(
        const std::string& message);
};
