#include "TestMacros.hpp"
#include "core/EasterEggs.hpp"
#include "persistence/SaveManager.hpp"
#include "world/TileMap.hpp"

#include <filesystem>
#include <string>

namespace {

void testTeamAndSecretsCatalog() {
    TEST_CHECK(std::string(neurostrike::kTeamNames[0]) == "Ram Kumar Sharma");
    TEST_CHECK(std::string(neurostrike::kTeamNames[1]) == "Nidhish Kumar");
    TEST_CHECK(std::string(neurostrike::kTeamNames[2]) == "Nishant Singh");
    TEST_CHECK(std::string(neurostrike::kTeamNames[3]) == "Praveen Maurya");
    TEST_CHECK(std::string(neurostrike::kClassInfo) == "CSE (AIML), 2nd Year, 4th Semester");
    TEST_CHECK(std::string(neurostrike::kCollegeInfo) ==
               "Noida Institute of Engineering and Technology (NIET), Greater Noida");
    TEST_CHECK(std::string(neurostrike::kProjectTag) == "ESD Project");
    TEST_CHECK(neurostrike::EasterEggTracker::totalSecrets() >= 20);
}

void testSecretMenuCodes() {
    neurostrike::EasterEggTracker tracker;
    auto feedWord = [&](const std::string& word) -> std::string {
        std::string matched;
        for (char c : word) {
            const std::string res = tracker.feedMenuChar(c);
            if (!res.empty()) matched = res;
        }
        return matched;
    };

    TEST_CHECK(feedWord("RAM") == "RAM");
    TEST_CHECK(feedWord("NIDHISH") == "NIDHISH");
    TEST_CHECK(feedWord("NISHANT") == "NISHANT");
    TEST_CHECK(feedWord("PRAVEEN") == "PRAVEEN");
    TEST_CHECK(feedWord("NIET") == "NIET");
}

void testDiscoveryAchievementsDevRoomAndSave() {
    neurostrike::SaveData save;
    TEST_CHECK(neurostrike::EasterEggTracker::foundCount(save) == 0);
    TEST_CHECK(!neurostrike::EasterEggTracker::isDevRoomUnlocked(save));

    for (const auto& def : neurostrike::allSecretDefs()) {
        if (std::string(def.id) == "dev_room_visited") continue;
        TEST_CHECK(neurostrike::EasterEggTracker::discover(def.id, save));
        TEST_CHECK(save.achievements.count(def.achievementId) == 1);
    }

    TEST_CHECK(neurostrike::EasterEggTracker::isDevRoomUnlocked(save));
    TEST_CHECK(neurostrike::EasterEggTracker::discover("dev_room_visited", save));
    TEST_CHECK(neurostrike::EasterEggTracker::foundCount(save) ==
               neurostrike::EasterEggTracker::totalSecrets());

    const std::string savePath = "test_easter_save.json";
    TEST_CHECK(neurostrike::SaveManager::save(savePath, save));
    neurostrike::SaveData loaded;
    TEST_CHECK(neurostrike::SaveManager::load(savePath, loaded));
    TEST_CHECK(neurostrike::EasterEggTracker::foundCount(loaded) ==
               neurostrike::EasterEggTracker::totalSecrets());
    std::filesystem::remove(savePath);
}

void testVivaQuestionsAndSpecialMaps() {
    const auto& qs = neurostrike::vivaQuestions();
    TEST_CHECK(qs.size() == 3);
    TEST_CHECK(std::string(qs[0].topic) == "BFS");
    TEST_CHECK(std::string(qs[1].topic) == "A*");
    TEST_CHECK(std::string(qs[2].topic) == "STATE MACHINES");

    neurostrike::TileMap vivaMap;
    std::string err;
    TEST_CHECK(vivaMap.loadFromFile(std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/levels/level6_viva.json", err));
    TEST_CHECK(vivaMap.interactableDefs().size() == 3);

    neurostrike::TileMap devMap;
    TEST_CHECK(devMap.loadFromFile(std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/levels/level7_devroom.json", err));
    TEST_CHECK(devMap.secretSpotDefs().size() == 4);
}

}  // namespace

int main() {
    testTeamAndSecretsCatalog();
    testSecretMenuCodes();
    testDiscoveryAchievementsDevRoomAndSave();
    testVivaQuestionsAndSpecialMaps();
    return 0;
}
