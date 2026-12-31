#pragma once

#include "persistence/SaveManager.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <vector>

namespace neurostrike {

inline constexpr const char* kTeamNames[4] = {
    "Ram Kumar Sharma",
    "Nidhish Kumar",
    "Nishant Singh",
    "Praveen Maurya"
};
inline constexpr const char* kClassInfo = "CSE (AIML), 2nd Year, 4th Semester";
inline constexpr const char* kCollegeInfo = "Noida Institute of Engineering and Technology (NIET), Greater Noida";
inline constexpr const char* kProjectTag = "ESD Project";

struct SecretDef {
    const char* id;
    const char* title;
    const char* achievementId;
    const char* hint;
};

inline const std::vector<SecretDef>& allSecretDefs() {
    static const std::vector<SecretDef> kDefs = {
        {"secret_room_ram",     "Ram's Strategy Corner",    "ACH_SECRET_ROOM_RAM",     "Level 1 NW Hidden Annex"},
        {"secret_room_nidhish", "Nidhish's Shader Den",     "ACH_SECRET_ROOM_NIDHISH", "Level 2 NE Hidden Annex"},
        {"secret_room_nishant", "Nishant's AI Bunker",      "ACH_SECRET_ROOM_NISHANT", "Level 3 SW Hidden Annex"},
        {"secret_room_praveen", "Praveen's Crypto Vault",   "ACH_SECRET_ROOM_PRAVEEN", "Level 4 SE Hidden Annex"},
        {"secret_room_team",    "ESD Project Time Capsule", "ACH_SECRET_ROOM_TEAM",    "Level 5 NW Hidden Annex"},

        {"banter_ram",          "Officer Ram's Banter",     "ACH_BANTER_RAM",          "Listen to Officer Ram on Level 1"},
        {"banter_nidhish",      "Guard Nidhish's Banter",   "ACH_BANTER_NIDHISH",      "Listen to Guard Nidhish on Level 2"},
        {"banter_nishant",      "Guard Nishant's Banter",   "ACH_BANTER_NISHANT",      "Listen to Guard Nishant on Level 3"},
        {"banter_praveen",      "Officer Praveen's Banter", "ACH_BANTER_PRAVEEN",      "Listen to Officer Praveen on Level 4"},

        {"landmark_niet_sign",  "NIET Greater Noida Sign",  "ACH_NIET_SIGN",           "Inspect NIET Signboard in Level 1"},
        {"landmark_aiml_lab",   "CSE (AIML) Server Lab",    "ACH_AIML_LAB",            "Enter AIML Lab in Level 2"},
        {"landmark_canteen",    "NIET Canteen Samosa Stop", "ACH_NIET_CANTEEN",        "Visit the Canteen in Level 3"},

        {"poster_viva",         "Viva Survival Poster",     "ACH_POSTER_VIVA",         "Read Viva Poster in Level 1"},
        {"poster_attendance",   "74.9% Attendance Poster",  "ACH_POSTER_ATTENDANCE",   "Read Attendance Poster in Level 2"},
        {"poster_assignments",  "11:58 PM Commit Poster",   "ACH_POSTER_ASSIGNMENTS",  "Read Assignment Poster in Level 3"},
        {"poster_deadlines",    "Deadline Alert Poster",    "ACH_POSTER_DEADLINES",    "Read Deadline Poster in Level 4"},
        {"poster_laptop",       "Works On My Laptop",       "ACH_POSTER_LAPTOP",       "Read Laptop Poster in Level 5"},

        {"code_ram",            "Menu Code: RAM",           "ACH_CODE_RAM",            "Type RAM in Main Menu"},
        {"code_nidhish",        "Menu Code: NIDHISH",       "ACH_CODE_NIDHISH",        "Type NIDHISH in Main Menu"},
        {"code_nishant",        "Menu Code: NISHANT",       "ACH_CODE_NISHANT",        "Type NISHANT in Main Menu"},
        {"code_praveen",        "Menu Code: PRAVEEN",       "ACH_CODE_PRAVEEN",        "Type PRAVEEN in Main Menu"},
        {"code_niet",           "Menu Code: NIET",          "ACH_CODE_NIET",           "Type NIET in Main Menu"},

        {"viva_boss_clear",     "Viva Boss Cleared",        "ACH_VIVA_BOSS",           "Beat the Secret Viva Boss Level"},
        {"dev_room_visited",    "Developer Room Unlocked",  "ACH_DEV_ROOM",            "Find all 23 other secrets to enter"}
    };
    return kDefs;
}

struct VivaQuestion {
    const char* topic;
    const char* prompt;
    const char* options[3];
    int correctIndex;  // 0, 1, or 2
};

inline const std::vector<VivaQuestion>& vivaQuestions() {
    static const std::vector<VivaQuestion> kQuestions = {
        {
            "BFS",
            "WHICH DATA STRUCTURE DOES BREADTH-FIRST SEARCH (BFS) USE?",
            {"1: STACK", "2: FIFO QUEUE", "3: HASH TABLE"},
            1
        },
        {
            "A*",
            "IN A* PATHFINDING, WHAT IS F(N) = G(N) + H(N)?",
            {"1: PATH COST + HEURISTIC", "2: RANDOM + DEPTH", "3: DEGREE * WEIGHT"},
            0
        },
        {
            "STATE MACHINES",
            "IN OUR GUARD FSM, WHAT TRIGGERS IDLE -> SUSPICIOUS?",
            {"1: GAME QUIT", "2: NOISE OR BRIEF SIGHTING", "3: FULL HEALTH"},
            1
        }
    };
    return kQuestions;
}

class EasterEggTracker {
public:
    void resetCodeBuffer() { codeBuffer_.clear(); }

    std::string feedMenuChar(char ch) {
        if (!std::isalpha(static_cast<unsigned char>(ch))) {
            return "";
        }
        codeBuffer_.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
        if (codeBuffer_.size() > 16) {
            codeBuffer_.erase(0, codeBuffer_.size() - 16);
        }
        static constexpr const char* kCodes[5] = {"NIDHISH", "NISHANT", "PRAVEEN", "NIET", "RAM"};
        for (const char* code : kCodes) {
            const std::string cStr(code);
            if (codeBuffer_.size() >= cStr.size() &&
                codeBuffer_.compare(codeBuffer_.size() - cStr.size(), cStr.size(), cStr) == 0) {
                codeBuffer_.clear();
                return cStr;
            }
        }
        return "";
    }

    static bool discover(const std::string& secretId, SaveData& save) {
        const auto& defs = allSecretDefs();
        const auto it = std::find_if(defs.begin(), defs.end(),
                                     [&](const SecretDef& d) { return secretId == d.id; });
        if (it == defs.end()) {
            return false;
        }
        const bool isNew = save.foundSecrets.insert(secretId).second;
        save.achievements.insert(it->achievementId);
        return isNew;
    }

    static int totalSecrets() {
        return static_cast<int>(allSecretDefs().size());
    }

    static int foundCount(const SaveData& save) {
        int count = 0;
        for (const auto& def : allSecretDefs()) {
            if (save.foundSecrets.count(def.id) > 0) {
                ++count;
            }
        }
        return count;
    }

    static bool isDevRoomUnlocked(const SaveData& save) {
        for (const auto& def : allSecretDefs()) {
            if (std::string(def.id) == "dev_room_visited") continue;
            if (save.foundSecrets.count(def.id) == 0) {
                return false;
            }
        }
        return true;
    }

private:
    std::string codeBuffer_;
};

}  // namespace neurostrike
