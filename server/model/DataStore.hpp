#pragma once

#include <unordered_map>
#include <vector>

#include "Channel.hpp"
#include "PrivateMessage.hpp"
#include "Reply.hpp"
#include "Team.hpp"
#include "Thread.hpp"
#include "User.hpp"

class DataStore {
  public:
    std::unordered_map<std::string, User> users;
    std::unordered_map<std::string, Team> teams;
    std::unordered_map<std::string, Channel> channels;
    std::unordered_map<std::string, Thread> threads;
    std::unordered_map<std::string, Reply> replies;
    std::vector<PrivateMessage> messages;

    // On peut mettre des fonctions query type DB ici
};
