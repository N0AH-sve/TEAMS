#include "SaveManager.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <ranges>
#include <vector>

namespace fs = std::filesystem;

void SaveManager::save(const DataStore& store) {
    validateSaveStructure();
    saveUsers(store);
    saveTeams(store);
    saveSubscriptions(store);
    saveChannels(store);
    saveThreads(store);
    saveReplies(store);
    saveMessages(store);
}

void SaveManager::saveUsers(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(USER_SAVE_FILE_PATH));
    for (const auto& user : store.getUsers() | std::views::values) {
        addUserToFile(saveFile, user);
    }
    saveFileTeardown(std::string(USER_SAVE_FILE_PATH));
}

void SaveManager::saveTeams(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(TEAM_SAVE_FILE_PATH));
    for (const auto& team : store.getTeams() | std::views::values) {
        addTeamToFile(saveFile, team);
    }
    saveFileTeardown(std::string(TEAM_SAVE_FILE_PATH));
}

void SaveManager::saveSubscriptions(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(SUBSCRIPTION_SAVE_FILE_PATH));
    for (const auto& team : store.getTeams() | std::views::values) {
        for (const auto& userUuid : team.user_uuids) {
            addSubscriptionToFile(saveFile, userUuid, team.uuid);
        }
    }
    saveFileTeardown(std::string(SUBSCRIPTION_SAVE_FILE_PATH));
}

void SaveManager::saveChannels(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(CHANNEL_SAVE_FILE_PATH));
    for (const auto& channel : store.getChannels() | std::views::values) {
        addChannelToFile(saveFile, channel);
    }
    saveFileTeardown(std::string(CHANNEL_SAVE_FILE_PATH));
}

void SaveManager::saveThreads(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(THREAD_SAVE_FILE_PATH));
    for (const auto& thread : store.getThreads() | std::views::values) {
        addThreadToFile(saveFile, thread);
    }
    saveFileTeardown(std::string(THREAD_SAVE_FILE_PATH));
}

void SaveManager::saveReplies(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(REPLY_SAVE_FILE_PATH));
    for (const auto& reply : store.getReplies() | std::views::values) {
        addReplyToFile(saveFile, reply);
    }
    saveFileTeardown(std::string(REPLY_SAVE_FILE_PATH));
}

void SaveManager::saveMessages(const DataStore& store) {
    auto saveFile = saveFileSetup(std::string(MESSAGE_SAVE_FILE_PATH));
    for (const auto& message : store.getMessages()) {
        addMessageToFile(saveFile, message);
    }
    saveFileTeardown(std::string(MESSAGE_SAVE_FILE_PATH));
}

void SaveManager::validateSaveStructure() {
    if (!fs::exists(SAVE_DIR_PATH)) {
        return;
    }
    if (!fs::is_directory(SAVE_DIR_PATH)) {
        throw std::runtime_error(
            std::format("Save directory name ({}) is already taken by a file",
                        SAVE_DIR_PATH));
    }
    for (const auto& saveFilePath : SAVE_FILE_PATHS) {
        if (fs::exists(saveFilePath) && !fs::is_regular_file(saveFilePath)) {
            throw std::runtime_error(std::format(
                "The name of a save file ({}) is already taken by a directory",
                saveFilePath));
        }
    }
}

std::ofstream SaveManager::saveFileSetup(const std::string& saveFilePath) {
    if (!fs::exists(SAVE_DIR_PATH)) {
        fs::create_directory(SAVE_DIR_PATH);
    } else if (!fs::is_directory(SAVE_DIR_PATH)) {
        throw std::runtime_error(
            std::format("Save directory name ({}) is already taken by a file",
                        SAVE_DIR_PATH));
    }

    const bool saveExists = fs::exists(saveFilePath);
    if (saveExists && !fs::is_regular_file(saveFilePath)) {
        throw std::runtime_error(std::format(
            "The name of a save file ({}) is already taken by a directory",
            saveFilePath));
    }

    const std::string backupFilePath = addBackupSuffix(saveFilePath);
    if (saveExists) {
        if (fs::exists(backupFilePath)) {
            if (!fs::is_regular_file(backupFilePath)) {
                throw std::runtime_error(
                    std::format("The name of a backup save file ({}) is "
                                "already taken by a directory",
                                backupFilePath));
            }
            fs::remove(backupFilePath);
        }
        fs::rename(saveFilePath, backupFilePath);
    }

    std::ofstream saveFile(saveFilePath);

    if (!saveFile) {
        if (saveExists) {
            std::cout << "Unable to create save file: " << saveFilePath
                      << ". Kept the previous one unchanged" << std::endl;
            fs::rename(backupFilePath, saveFilePath);
        }
        throw std::runtime_error(
            std::format("Unable to create save file: {}", saveFilePath));
    }

    return saveFile;
}

void SaveManager::saveFileTeardown(const std::string& saveFilePath) {
    const std::string backupFilePath = addBackupSuffix(saveFilePath);

    if (fs::exists(addBackupSuffix(saveFilePath))) {
        if (!fs::exists(saveFilePath)) {
            fs::rename(backupFilePath, saveFilePath);
        } else {
            fs::remove(backupFilePath);
        }
    }
}

std::string SaveManager::addBackupSuffix(const std::string& saveFilePath) {
    return saveFilePath + std::string(SAVE_FILE_BACKUP_SUFFIX);
}

std::string SaveManager::formatString(const std::string& str) {
    std::string formattedString;

    for (const auto& character : str) {
        if (character == '"') {
            formattedString += '"';
        }
        formattedString += character;
    }

    return '"' + formattedString + '"';
}

// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
std::string SaveManager::parseString(const std::string& str) {
    if (str.length() < 2 || (str[0] != '"' && str[str.length() - 1] != '"')) {
        throw std::invalid_argument(
            "string does not start or finish by double quotes");
    }

    std::string parsedString;
    for (size_t i = 1; i < str.length() - 1; i++) {
        if (str[i] == '"') {
            if (i == str.length() - 1 || str[i + 1] != '"') {
                throw std::invalid_argument(std::format(
                    "Single double quote found anywhere other than at the "
                    "boundaries of string (index: {})",
                    i));
            }
            i++;
        }
        parsedString += str[i];
    }
    return parsedString;
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

void SaveManager::addUserToFile(std::ofstream& file, const User& user) {
    file << user.uuid << ',' << formatString(user.name) << std::endl;
}

void SaveManager::addTeamToFile(std::ofstream& file, const Team& team) {
    file << team.uuid << ',' << formatString(team.name) << ','
         << formatString(team.description) << std::endl;
}

void SaveManager::addSubscriptionToFile(std::ofstream& file,
                                        const std::string& userUuid,
                                        const std::string& teamUuid) {
    file << userUuid << ',' << teamUuid << std::endl;
}

void SaveManager::addChannelToFile(std::ofstream& file,
                                   const Channel& channel) {
    file << channel.uuid << ',' << channel.team_uuid << ','
         << formatString(channel.name) << ','
         << formatString(channel.description) << std::endl;
}

void SaveManager::addThreadToFile(std::ofstream& file, const Thread& thread) {
    file << thread.uuid << ',' << thread.channel_uuid << ','
         << thread.creator_uuid << ',' << formatString(thread.title) << ','
         << formatString(thread.body) << ',' << thread.timestamp << std::endl;
}

void SaveManager::addReplyToFile(std::ofstream& file, const Reply& reply) {
    file << reply.uuid << ',' << reply.thread_uuid << ',' << reply.user_uuid
         << ',' << formatString(reply.body) << ',' << reply.timestamp
         << std::endl;
}

void SaveManager::addMessageToFile(std::ofstream& file,
                                   const PrivateMessage& message) {
    file << message.sender_uuid << ',' << message.receiver_uuid << ','
         << formatString(message.body) << ',' << message.timestamp << std::endl;
}

void SaveManager::load(DataStore& store) {
    validateSaveStructure();

    store.setUsers({});
    store.setTeams({});
    store.setChannels({});
    store.setThreads({});
    store.setReplies({});
    store.setMessages({});

    loadUsers(store);
    loadTeams(store);
    loadSubscriptions(store);
    loadChannels(store);
    loadThreads(store);
    loadReplies(store);
    loadMessages(store);
}

// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
void SaveManager::loadUsers(DataStore& store) {
    const std::string saveFilePath(USER_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 2, saveFilePath, lineNumber);

            if (const User user{
                    .uuid = fields[0], .name = fields[1], .team_uuids = {}};
                !store.addUser(user)) {
                throw std::runtime_error(
                    std::format("Unable to load user in {} at line {}",
                                saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

void SaveManager::loadTeams(DataStore& store) {
    const std::string saveFilePath(TEAM_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 3, saveFilePath, lineNumber);

            const Team team{.uuid = fields[0],
                            .name = fields[1],
                            .description = fields[2],
                            .user_uuids = {},
                            .channel_uuids = {}};
            if (!store.addTeam(team)) {
                throw std::runtime_error(
                    std::format("Unable to load team in {} at line {}",
                                saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

void SaveManager::loadSubscriptions(DataStore& store) {
    const std::string saveFilePath(SUBSCRIPTION_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 2, saveFilePath, lineNumber);

            if (!store.subscribeUserToTeam(fields[0], fields[1])) {
                throw std::runtime_error(
                    std::format("Unable to load subscription in {} at line {}",
                                saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

void SaveManager::loadChannels(DataStore& store) {
    const std::string saveFilePath(CHANNEL_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 4, saveFilePath, lineNumber);

            const Channel channel{.uuid = fields[0],
                                  .team_uuid = fields[1],
                                  .name = fields[2],
                                  .description = fields[3],
                                  .thread_uuids = {}};
            if (!store.addChannel(channel)) {
                throw std::runtime_error(
                    std::format("Unable to load channel in {} at line {}",
                                saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

void SaveManager::loadThreads(DataStore& store) {
    const std::string saveFilePath(THREAD_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 6, saveFilePath, lineNumber);

            const Thread thread{.uuid = fields[0],
                                .channel_uuid = fields[1],
                                .creator_uuid = fields[2],
                                .title = fields[3],
                                .body = fields[4],
                                .timestamp = parseTimestamp(
                                    fields[5], saveFilePath, lineNumber),
                                .reply_ids = {}};
            if (!store.addThread(thread)) {
                throw std::runtime_error(
                    std::format("Unable to load thread in {} at line {}",
                                saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

void SaveManager::loadReplies(DataStore& store) {
    const std::string saveFilePath(REPLY_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 5, saveFilePath, lineNumber);

            const Reply reply{.uuid = fields[0],
                              .thread_uuid = fields[1],
                              .user_uuid = fields[2],
                              .body = fields[3],
                              .timestamp = parseTimestamp(
                                  fields[4], saveFilePath, lineNumber)};
            if (!store.addReply(reply.uuid, reply)) {
                throw std::runtime_error(
                    std::format("Unable to load reply in {} at line {}",
                                saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

void SaveManager::loadMessages(DataStore& store) {
    const std::string saveFilePath(MESSAGE_SAVE_FILE_PATH);
    auto saveFile = loadFileSetup(saveFilePath);
    if (!saveFile) {
        return;
    }

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(*saveFile, line)) {
        lineNumber++;
        try {
            const auto fields = splitSaveLine(line);
            validateFieldCount(fields, 4, saveFilePath, lineNumber);

            const PrivateMessage message{
                .sender_uuid = fields[0],
                .receiver_uuid = fields[1],
                .body = fields[2],
                .timestamp =
                    parseTimestamp(fields[3], saveFilePath, lineNumber)};

            if (!store.addPrivateMessage(message)) {
                throw std::runtime_error(std::format(
                    "Unable to load private message in {} at line {}",
                    saveFilePath, lineNumber));
            }
        } catch (const std::exception& exception) {
            throwLoadRowError(saveFilePath, lineNumber, exception);
        }
    }
}

std::optional<std::ifstream> SaveManager::loadFileSetup(
    const std::string& saveFilePath) {
    if (!fs::exists(saveFilePath)) {
        return std::nullopt;
    }

    std::ifstream saveFile(saveFilePath);
    if (!saveFile) {
        throw std::runtime_error(std::format("Cannot read {}", saveFilePath));
    }
    return saveFile;
}

std::vector<std::string> SaveManager::splitSaveLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string currentField;
    bool isInQuotes = false;

    const auto addField = [&fields](const std::string& rawField) {
        if (rawField.empty()) {
            fields.push_back(rawField);
            return;
        }
        const bool startsQuoted = rawField.front() == '"';
        const bool endsQuoted = rawField.back() == '"';

        if (startsQuoted != endsQuoted) {
            throw std::invalid_argument(
                "Malformed row: mismatched quote boundaries");
        }

        if (startsQuoted || endsQuoted) {
            fields.push_back(parseString(rawField));
            return;
        }
        fields.push_back(rawField);
    };

    for (size_t i = 0; i < line.length(); i++) {
        const char character = line[i];

        if (character == '"') {
            if (isInQuotes && i + 1 < line.length() && line[i + 1] == '"') {
                currentField += '"';
                currentField += '"';
                i++;
                continue;
            }
            isInQuotes = !isInQuotes;
            currentField += character;
            continue;
        }

        if (character == ',' && !isInQuotes) {
            addField(currentField);
            currentField.clear();
            continue;
        }

        currentField += character;
    }

    if (isInQuotes) {
        throw std::invalid_argument("Malformed row: unclosed quotes");
    }

    addField(currentField);
    return fields;
}

void SaveManager::validateFieldCount(const std::vector<std::string>& fields,
                                     const size_t expectedCount,
                                     const std::string& saveFilePath,
                                     const size_t lineNumber) {
    if (fields.size() != expectedCount) {
        throw std::runtime_error(std::format(
            "Invalid format in {} at line {}: expected {} fields, "
            "got {}",
            saveFilePath, lineNumber, expectedCount, fields.size()));
    }
}

time_t SaveManager::parseTimestamp(const std::string& rawTimestamp,
                                   const std::string& saveFilePath,
                                   const size_t lineNumber) {
    size_t parsedLength = 0;

    const auto timestampAsInteger = std::stoll(rawTimestamp, &parsedLength);
    if (parsedLength != rawTimestamp.size()) {
        throw std::runtime_error(
            std::format("Invalid timestamp in {} at line {}: {}", saveFilePath,
                        lineNumber, rawTimestamp));
    }
    return timestampAsInteger;
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

void SaveManager::throwLoadRowError(const std::string& saveFilePath,
                                    const size_t lineNumber,
                                    const std::exception& exception) {
    throw std::runtime_error(
        std::format("Error while loading '{}' at line {}: {}", saveFilePath,
                    lineNumber, exception.what()));
}
