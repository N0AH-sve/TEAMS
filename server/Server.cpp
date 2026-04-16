#include "Server.hpp"

#include <csignal>
#include <iostream>
#include <utility>

#include "Socket.hpp"

volatile std::sig_atomic_t Server::_isRunning = 0;

Server::Server(const uint16_t port) : _port(port), _clientHandler(_store) {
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
        if (const int waitResult = _pollManager.wait(-1); waitResult == -1) {
            continue;
        }

        for (const auto& fd : _pollManager.getErrorFds()) {
            if (fd != _socket.fd()) {
                disconnectClient(fd);
            }
        }

        for (const auto& fd : _pollManager.getReadReadyFds()) {
            if (fd == _socket.fd()) {
                acceptNewClient();
            } else {
                if (_clientHandler.onReadable(fd) == ReadStatus::DISCONNECT) {
                    disconnectClient(fd);
                }
            }
        }
        for (const auto& fd : _pollManager.getWriteReadyFds()) {
            if (_clientHandler.onWritable(fd) == WriteStatus::ERROR) {
                disconnectClient(fd);
            }
        }

        syncClientPollEvents();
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
        Socket clientSocket = _socket.accept();
        const int clientFd = clientSocket.fd();
        _clientHandler.onConnect(std::move(clientSocket));
        _pollManager.addFd(clientFd, POLLIN);
        std::cout << "New connection" << std::endl;
    } catch (const std::runtime_error&) {
        std::cout << "acceptNewClient was called, but no clients to accept"
                  << std::endl;
    }
}

void Server::disconnectClient(const int fd) {
    _pollManager.removeFd(fd);
    _clientHandler.onDisconnect(fd);
}

void Server::syncClientPollEvents() {
    for (const int fd : _clientHandler.getClientFds()) {
        short events = POLLIN;
        if (_clientHandler.hasPendingOutgoing(fd)) {
            events |= POLLOUT;
        }
        _pollManager.updateFdEvents(fd, events);
    }
}

