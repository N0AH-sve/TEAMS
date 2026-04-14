#pragma once

#include <ctime>
#include <exception>
#include <string_view>
#include <vector>

#include "../model/DataStore.hpp"

class SaveManager {
  public:
    static void save(const DataStore& store);
    static void load(DataStore& store);

  private:
    static constexpr std::string_view SAVE_DIR_PATH = ".myteams/";

    static constexpr std::string_view USER_SAVE_FILE_PATH = ".myteams/users";
    static constexpr std::string_view TEAM_SAVE_FILE_PATH = ".myteams/teams";
    static constexpr std::string_view SUBSCRIPTION_SAVE_FILE_PATH =
        ".myteams/subscriptions";
    static constexpr std::string_view CHANNEL_SAVE_FILE_PATH =
        ".myteams/channels";
    static constexpr std::string_view THREAD_SAVE_FILE_PATH =
        ".myteams/threads";
    static constexpr std::string_view REPLY_SAVE_FILE_PATH = ".myteams/replies";
    static constexpr std::string_view MESSAGE_SAVE_FILE_PATH =
        ".myteams/messages";

    static constexpr auto SAVE_FILE_PATHS =
        std::array{USER_SAVE_FILE_PATH,         TEAM_SAVE_FILE_PATH,
                   SUBSCRIPTION_SAVE_FILE_PATH, CHANNEL_SAVE_FILE_PATH,
                   THREAD_SAVE_FILE_PATH,       REPLY_SAVE_FILE_PATH,
                   MESSAGE_SAVE_FILE_PATH};

    static constexpr std::string_view SAVE_FILE_BACKUP_SUFFIX = ".old";

    static void validateSaveStructure();

    static std::string addBackupSuffix(const std::string& saveFilePath);

    static std::string formatString(const std::string& str);
    static std::string parseString(const std::string& str);

    static std::ofstream saveFileSetup(const std::string& saveFilePath);
    static void saveFileTeardown(const std::string& saveFilePath);

    static void saveUsers(const DataStore& store);
    static void saveTeams(const DataStore& store);
    static void saveSubscriptions(const DataStore& store);
    static void saveChannels(const DataStore& store);
    static void saveThreads(const DataStore& store);
    static void saveReplies(const DataStore& store);
    static void saveMessages(const DataStore& store);

    static void addUserToFile(std::ofstream& file, const User& user);
    static void addTeamToFile(std::ofstream& file, const Team& team);
    static void addSubscriptionToFile(std::ofstream& file,
                                      const std::string& userUuid,
                                      const std::string& teamUuid);
    static void addChannelToFile(std::ofstream& file, const Channel& channel);
    static void addThreadToFile(std::ofstream& file, const Thread& thread);
    static void addReplyToFile(std::ofstream& file, const Reply& reply);
    static void addMessageToFile(std::ofstream& file,
                                 const PrivateMessage& message);

    static std::optional<std::ifstream> loadFileSetup(
        const std::string& saveFilePath);
    static std::vector<std::string> splitSaveLine(const std::string& line);
    static void validateFieldCount(const std::vector<std::string>& fields,
                                   size_t expectedCount,
                                   const std::string& saveFilePath,
                                   size_t lineNumber);
    static time_t parseTimestamp(const std::string& rawTimestamp,
                                 const std::string& saveFilePath,
                                 size_t lineNumber);
    [[noreturn]] static void throwLoadRowError(const std::string& saveFilePath,
                                               size_t lineNumber,
                                               const std::exception& exception);

    static void loadUsers(DataStore& store);
    static void loadTeams(DataStore& store);
    static void loadSubscriptions(DataStore& store);
    static void loadChannels(DataStore& store);
    static void loadThreads(DataStore& store);
    static void loadReplies(DataStore& store);
    static void loadMessages(DataStore& store);
};
