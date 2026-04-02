#pragma once

#include <string_view>

#include "model/DataStore.hpp"

class SaveManager {
  public:
    void save(const DataStore& store);
    void load(DataStore& store);

  private:
    static constexpr std::string_view PATH = "./.myteams/";

    void _saveUsers(const DataStore& store);
    void _saveTeams(const DataStore& store);
    void _saveChannels(const DataStore& store);
    void _saveThreads(const DataStore& store);
    void _saveReplies(const DataStore& store);
    void _saveMessages(const DataStore& store);
};
