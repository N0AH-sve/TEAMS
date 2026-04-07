#include "SaveManager.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <ranges>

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

void SaveManager::load([[maybe_unused]] DataStore& store) {}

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
        fs::rename(saveFilePath, backupFilePath);
    }

    std::ofstream saveFile(saveFilePath);

    if (!saveFile) {
        if (saveExists) {
            std::cout << "Unable to create save file: " << saveFilePath
                      << ". Kept the previous one unchanged";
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
