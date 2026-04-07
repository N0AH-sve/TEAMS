#include "SaveManager.hpp"

#include <filesystem>
#include <format>

namespace fs = std::filesystem;

void SaveManager::save([[maybe_unused]] const DataStore& store) {}

void SaveManager::load([[maybe_unused]] DataStore& store) {}

void SaveManager::_saveUsers([[maybe_unused]] const DataStore& store) {}

void SaveManager::_saveTeams([[maybe_unused]] const DataStore& store) {}

void SaveManager::_saveChannels([[maybe_unused]] const DataStore& store) {}

void SaveManager::_saveThreads([[maybe_unused]] const DataStore& store) {}

void SaveManager::_saveReplies([[maybe_unused]] const DataStore& store) {}

void SaveManager::_saveMessages([[maybe_unused]] const DataStore& store) {}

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
