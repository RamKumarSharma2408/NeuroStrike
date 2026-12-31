#pragma once

#include <array>
#include <string>
#include <unordered_set>

namespace neurostrike {

struct SaveData {
    int currentLevel = 1;
    int sfxVolume = 80;
    int musicVolume = 50;
    int difficulty = 1;  // 0 = Recruit, 1 = Operative, 2 = Ghost
    bool fullscreen = false;
    int coins = 0;
    int equippedSkin = 0;
    int equippedKnife = 0;
    std::unordered_set<int> unlockedSkins{0};
    std::unordered_set<int> unlockedKnives{0};
    std::array<int, 5> levelStars{0, 0, 0, 0, 0};
    std::unordered_set<std::string> unlockedUpgrades;
    std::unordered_set<std::string> usedQuestionIds;
    std::unordered_set<std::string> achievements;
    std::unordered_set<std::string> foundSecrets;
};

/**
 * Persists player level, audio volumes, unlocked upgrades, and used upgrade-question IDs to JSON.
 * Missing or corrupted files safely fall back to default SaveData.
 */
class SaveManager {
public:
    static bool load(const std::string& path, SaveData& outData);
    static bool save(const std::string& path, const SaveData& data);
};

}  // namespace neurostrike
