#include "Server.hpp"

#include <csignal>
#include <iostream>

#include "Socket.hpp"

volatile std::sig_atomic_t Server::_isRunning = 0;

Server::Server(const uint16_t port) : _port(port), _clientHandler(_store) {
    const Socket socket(_port);

    _socket = Socket::createTcpIpv4();
    _socket.setAddressForReuse(true);

    _address.sin_family = AF_INET;
    _address.sin_port = Socket::hostToNetwork16(_port);
    _address.sin_addr.s_addr = INADDR_ANY;

    _socket.bind(_address);
    _socket.listen(SOCKET_QUEUE_SIZE);

    _pollManager.addFd(_socket.fd(), POLLIN);

    SaveManager::load(_store);
}

void Server::run() {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    _isRunning = 1;
    while (_isRunning != 0) {
        _pollManager.wait(-1);

        for (const auto& pollFd : _pollManager.fds()) {
            if ((pollFd.revents & POLLIN) != 0) {
                if (pollFd.fd == _socket.fd()) {
                    acceptNewClient();
                } else {
                    _clientHandler.onReadable(pollFd.fd);
                }
            } else if ((pollFd.revents & POLLOUT) != 0) {
                _clientHandler.onWritable(pollFd.fd);
            }
        }
    }
    stop();
}

void Server::stop() const {
    std::cout << "Creating data backup..." << std::endl;
    SaveManager::save(_store);
    std::cout << "Exiting now" << std::endl;
}

void Server::signalHandler(const int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        _isRunning = 0;
    }
}

void Server::acceptNewClient() {
    try {
        const Socket clientSocket = _socket.accept();
        const int clientFd = clientSocket.fd();
        _pollManager.addFd(clientFd, POLLIN);
        _clientHandler.onConnect(clientFd);
    } catch (const std::runtime_error&) {
        std::cout << "acceptNewClient was called, but no clients to accept"
                  << std::endl;
    }
    std::cout << "New connection" << std::endl;
}
