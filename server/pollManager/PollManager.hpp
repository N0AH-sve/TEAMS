#pragma once

#include <sys/poll.h>

#include <vector>

class PollManager {
  public:
    void addFd(int fd, short events);
    void updateFdEvents(int fd, short events);
    void removeFd(int fd);
    int wait(int timeoutMs = -1);

    std::vector<pollfd>& fds();
    bool containsFd(int fd);

  private:
    std::vector<pollfd> _fds;
};
