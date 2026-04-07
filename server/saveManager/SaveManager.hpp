#pragma once

#include <string_view>

#include "../model/DataStore.hpp"

class SaveManager {
  public:
    static void save(const DataStore& store);
    static void load(DataStore& store);

  private:
    static constexpr std::string_view PATH = "./.myteams/";

    static void _saveUsers(const DataStore& store);
    static void _saveTeams(const DataStore& store);
    static void _saveChannels(const DataStore& store);
    static void _saveThreads(const DataStore& store);
    static void _saveReplies(const DataStore& store);
    static void _saveMessages(const DataStore& store);
};
