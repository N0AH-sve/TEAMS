#pragma once

#include <string_view>

#include "../model/DataStore.hpp"

class SaveManager {
  public:
    static void save(const DataStore& store);
    static void load(DataStore& store);

  private:
    static constexpr std::string_view SAVE_DIR_PATH = ".myteams/";

    static constexpr std::string_view USER_SAVE_FILE_PATH = ".myteams/users";
    static constexpr std::string_view TEAM_SAVE_FILE_PATH = ".myteams/teams";
    static constexpr std::string_view CHANNEL_SAVE_FILE_PATH =
        ".myteams/channels";
    static constexpr std::string_view THREAD_SAVE_FILE_PATH =
        ".myteams/threads";
    static constexpr std::string_view REPLY_SAVE_FILE_PATH = ".myteams/replies";
    static constexpr std::string_view MESSAGE_SAVE_FILE_PATH =
        ".myteams/messages";

    static constexpr auto SAVE_FILE_PATHS = std::array{
        USER_SAVE_FILE_PATH,   TEAM_SAVE_FILE_PATH,  CHANNEL_SAVE_FILE_PATH,
        THREAD_SAVE_FILE_PATH, REPLY_SAVE_FILE_PATH, MESSAGE_SAVE_FILE_PATH};

    static constexpr std::string_view SAVE_FILE_BACKUP_SUFFIX = ".old";

    static void _saveUsers(const DataStore& store);
    static void _saveTeams(const DataStore& store);
    static void _saveChannels(const DataStore& store);
    static void _saveThreads(const DataStore& store);
    static void _saveReplies(const DataStore& store);
    static void _saveMessages(const DataStore& store);

    static void validateSaveStructure();

    static std::ofstream saveSetup(const std::string& saveFilePath);
    static void saveTeardown(const std::string& saveFilePath);

    static std::string addBackupSuffix(const std::string& saveFilePath);

    static std::string formatString(const std::string& str);
    static std::string parseString(const std::string& str);
};
