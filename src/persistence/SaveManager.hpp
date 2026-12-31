#pragma once

#include <string>
#include <unordered_set>

namespace neurostrike {

struct SaveData {
    int currentLevel = 1;
    int sfxVolume = 80;
    int musicVolume = 50;
    std::unordered_set<std::string> unlockedUpgrades;
    std::unordered_set<std::string> usedQuestionIds;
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
