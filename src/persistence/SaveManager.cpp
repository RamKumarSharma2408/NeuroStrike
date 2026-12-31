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
        if (root.contains("difficulty") && root.at("difficulty").is_number_integer()) {
            outData.difficulty = std::clamp(root.at("difficulty").get<int>(), 0, 2);
        }
        if (root.contains("fullscreen") && root.at("fullscreen").is_boolean()) {
            outData.fullscreen = root.at("fullscreen").get<bool>();
        }
        if (root.contains("coins") && root.at("coins").is_number_integer()) {
            outData.coins = std::max(0, root.at("coins").get<int>());
        }
        if (root.contains("equippedSkin") && root.at("equippedSkin").is_number_integer()) {
            outData.equippedSkin = std::clamp(root.at("equippedSkin").get<int>(), 0, 2);
        }
        if (root.contains("equippedKnife") && root.at("equippedKnife").is_number_integer()) {
            outData.equippedKnife = std::clamp(root.at("equippedKnife").get<int>(), 0, 2);
        }
        if (root.contains("unlockedSkins") && root.at("unlockedSkins").is_array()) {
            for (const auto& item : root.at("unlockedSkins")) {
                if (item.is_number_integer()) outData.unlockedSkins.insert(item.get<int>());
            }
        }
        if (root.contains("unlockedKnives") && root.at("unlockedKnives").is_array()) {
            for (const auto& item : root.at("unlockedKnives")) {
                if (item.is_number_integer()) outData.unlockedKnives.insert(item.get<int>());
            }
        }
        if (root.contains("levelStars") && root.at("levelStars").is_array()) {
            const auto& arr = root.at("levelStars");
            for (size_t i = 0; i < std::min<size_t>(5, arr.size()); ++i) {
                if (arr[i].is_number_integer()) {
                    outData.levelStars[i] = std::clamp(arr[i].get<int>(), 0, 3);
                }
            }
        }
        if (root.contains("achievements") && root.at("achievements").is_array()) {
            for (const auto& item : root.at("achievements")) {
                if (item.is_string()) {
                    outData.achievements.insert(item.get<std::string>());
                }
            }
        }
        if (root.contains("foundSecrets") && root.at("foundSecrets").is_array()) {
            for (const auto& item : root.at("foundSecrets")) {
                if (item.is_string()) {
                    outData.foundSecrets.insert(item.get<std::string>());
                }
            }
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
        root["difficulty"] = std::clamp(data.difficulty, 0, 2);
        root["fullscreen"] = data.fullscreen;
        root["coins"] = std::max(0, data.coins);
        root["equippedSkin"] = std::clamp(data.equippedSkin, 0, 2);
        root["equippedKnife"] = std::clamp(data.equippedKnife, 0, 2);
        root["unlockedSkins"] = data.unlockedSkins;
        root["unlockedKnives"] = data.unlockedKnives;
        root["levelStars"] = data.levelStars;
        root["unlockedUpgrades"] = data.unlockedUpgrades;
        root["usedQuestionIds"] = data.usedQuestionIds;
        root["achievements"] = data.achievements;
        root["foundSecrets"] = data.foundSecrets;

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
