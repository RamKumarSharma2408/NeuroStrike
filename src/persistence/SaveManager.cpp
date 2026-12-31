#include "persistence/SaveManager.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

namespace neurostrike {

bool SaveManager::load(const std::string& path, SaveData& outData) {
    outData = SaveData{};

    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const std::exception&) {
        outData = SaveData{};
        return false;
    }

    if (!root.is_object()) {
        outData = SaveData{};
        return false;
    }

    try {
        if (root.contains("currentLevel") && root.at("currentLevel").is_number_integer()) {
            outData.currentLevel = std::clamp(root.at("currentLevel").get<int>(), 1, 5);
        }
        if (root.contains("sfxVolume") && root.at("sfxVolume").is_number_integer()) {
            outData.sfxVolume = std::clamp(root.at("sfxVolume").get<int>(), 0, 100);
        }
        if (root.contains("musicVolume") && root.at("musicVolume").is_number_integer()) {
            outData.musicVolume = std::clamp(root.at("musicVolume").get<int>(), 0, 100);
        }
        if (root.contains("unlockedUpgrades") && root.at("unlockedUpgrades").is_array()) {
            for (const auto& item : root.at("unlockedUpgrades")) {
                if (item.is_string()) {
                    outData.unlockedUpgrades.insert(item.get<std::string>());
                }
            }
        }
        if (root.contains("usedQuestionIds") && root.at("usedQuestionIds").is_array()) {
            for (const auto& item : root.at("usedQuestionIds")) {
                if (item.is_string()) {
                    outData.usedQuestionIds.insert(item.get<std::string>());
                }
            }
        }
    } catch (const std::exception&) {
        outData = SaveData{};
        return false;
    }

    return true;
}

bool SaveManager::save(const std::string& path, const SaveData& data) {
    try {
        const std::filesystem::path p(path);
        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path());
        }

        nlohmann::json root;
        root["currentLevel"] = std::clamp(data.currentLevel, 1, 5);
        root["sfxVolume"] = std::clamp(data.sfxVolume, 0, 100);
        root["musicVolume"] = std::clamp(data.musicVolume, 0, 100);
        root["unlockedUpgrades"] = data.unlockedUpgrades;
        root["usedQuestionIds"] = data.usedQuestionIds;

        std::ofstream file(path, std::ios::trunc);
        if (!file.is_open()) {
            return false;
        }
        file << root.dump(2) << '\n';
        return file.good();
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace neurostrike
