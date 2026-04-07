#pragma once

#include <sys/poll.h>

#include <vector>

class PollManager {
  public:
    void addFd(int fd, short events);
    void updateFdEvents(int fd, short events);
    void removeFd(int fd);
    int wait(int timeoutMs = -1);

    bool containsFd(int fd);

    [[nodiscard]] std::vector<int> getReadReadyFds() const;
    [[nodiscard]] std::vector<int> getWriteReadyFds() const;
    [[nodiscard]] std::vector<int> getErrorFds() const;

  private:
    std::vector<pollfd> _fds;
};
