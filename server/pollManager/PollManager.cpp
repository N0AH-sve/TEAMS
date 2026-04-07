#include "PollManager.hpp"

#include <sys/poll.h>

#include <algorithm>
#include <vector>

void PollManager::addFd(const int fd, const short events) {
    if (fd < 0 || containsFd(fd)) {
        return;
    }
    _fds.push_back({.fd = fd, .events = events, .revents = 0});
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void PollManager::updateFdEvents(const int fd, const short events) {
    const auto it = std::ranges::find_if(
        _fds, [fd](const pollfd& entry) { return entry.fd == fd; });

    if (it == _fds.end()) {
        return;
    }

    it->events = events;
    it->revents = 0;
}

void PollManager::removeFd(const int fd) {
    std::erase_if(_fds, [fd](const pollfd& entry) { return entry.fd == fd; });
}

int PollManager::wait(const int timeoutMs) {
    return poll(_fds.data(), _fds.size(), timeoutMs);
}

bool PollManager::containsFd(const int fd) {
    return std::ranges::any_of(
        _fds, [fd](const pollfd& entry) { return entry.fd == fd; });
}

std::vector<int> PollManager::getReadReadyFds() const {
    std::vector<int> fds;
    for (const auto& pollFd : _fds) {
        if ((pollFd.revents & POLLIN) != 0) {
            fds.push_back(pollFd.fd);
        }
    }
    return fds;
}

std::vector<int> PollManager::getWriteReadyFds() const {
    std::vector<int> fds;
    for (const auto& pollFd : _fds) {
        if ((pollFd.revents & POLLOUT) != 0) {
            fds.push_back(pollFd.fd);
        }
    }
    return fds;
}

std::vector<int> PollManager::getErrorFds() const {
    std::vector<int> fds;
    for (const auto& pollFd : _fds) {
        if ((pollFd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) {
            fds.push_back(pollFd.fd);
        }
    }
    return fds;
}

