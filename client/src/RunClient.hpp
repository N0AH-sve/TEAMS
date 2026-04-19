/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** RunClient
*/

#pragma once
#include <string>
#include <vector>

namespace client {
class RunClient {
  public:
    explicit RunClient(int argc, char** argv);

    [[nodiscard]] int run() const;

  private:
    void printUsage() const;
    std::vector<std::string> _args;
};
}  // namespace client
