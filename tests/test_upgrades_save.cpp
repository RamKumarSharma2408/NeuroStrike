#include "combat/CombatSystem.hpp"
#include "persistence/SaveManager.hpp"
#include "puzzle/ArithmeticPuzzle.hpp"
#include "puzzle/CipherPuzzle.hpp"
#include "puzzle/LogicGridPuzzle.hpp"

#include "TestMacros.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>

namespace {

void typeString(neurostrike::Puzzle& puzzle, const std::string& s) {
    for (char ch : s) {
        neurostrike::PuzzleInput in;
        in.textChar = ch;
        puzzle.handleInput(in);
    }
    neurostrike::PuzzleInput enter;
    enter.key = neurostrike::PuzzleKey::Action;
    puzzle.handleInput(enter);
}

void testArithmeticAndNonRepeatingRetry() {
    std::unordered_set<std::string> used;
    neurostrike::ArithmeticPuzzle p1;
    p1.setUsedQuestionIds(&used);
    p1.start(1);
    const std::string id1 = p1.questionId();
    TEST_CHECK(!id1.empty());

    // Wrong answer -> Lost
    typeString(p1, std::to_string(p1.expectedAnswer() + 7));
    TEST_CHECK(p1.status() == neurostrike::PuzzleStatus::Lost);

    // Retry with used ID recorded -> must get a different question ID
    used.insert(id1);
    neurostrike::ArithmeticPuzzle p2;
    p2.setUsedQuestionIds(&used);
    p2.start(1);
    TEST_CHECK(p2.questionId() != id1);

    // Correct answer -> Won
    typeString(p2, std::to_string(p2.expectedAnswer()));
    TEST_CHECK(p2.status() == neurostrike::PuzzleStatus::Won);

    // Timeout
    neurostrike::ArithmeticPuzzle p3;
    p3.start(2);
    p3.update(40.0f);
    TEST_CHECK(p3.status() == neurostrike::PuzzleStatus::TimedOut);
}

void testCipherWinLoseTimeout() {
    neurostrike::CipherPuzzle p1;
    p1.start(1);
    typeString(p1, p1.expectedWord());
    TEST_CHECK(p1.status() == neurostrike::PuzzleStatus::Won);

    neurostrike::CipherPuzzle p2;
    p2.start(2);
    typeString(p2, "WRONGWORD");
    TEST_CHECK(p2.status() == neurostrike::PuzzleStatus::Lost);

    neurostrike::CipherPuzzle p3;
    p3.start(3);
    p3.update(40.0f);
    TEST_CHECK(p3.status() == neurostrike::PuzzleStatus::TimedOut);
}

void testLogicGridBankAndAnswers() {
    neurostrike::LogicGridPuzzle logic;
    std::string err;
    const std::string bankPath = std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/puzzles/upgrade_logic.json";
    TEST_CHECK(logic.loadBank(bankPath, err) && err.empty());
    TEST_CHECK(logic.bank().size() >= 6);

    for (const auto& q : logic.bank()) {
        TEST_CHECK(q.correctIndex >= 0 && q.correctIndex < 4);
    }

    logic.start(1);
    const int correct = logic.currentQuestion().correctIndex;
    const neurostrike::PuzzleKey keys[4] = {
        neurostrike::PuzzleKey::Num1,
        neurostrike::PuzzleKey::Num2,
        neurostrike::PuzzleKey::Num3,
        neurostrike::PuzzleKey::Num4
    };
    logic.handleInput({false, 0, 0, keys[correct], '\0'});
    TEST_CHECK(logic.status() == neurostrike::PuzzleStatus::Won);

    logic.start(1);
    const int wrong = (correct + 1) % 4;
    logic.handleInput({false, 0, 0, keys[wrong], '\0'});
    TEST_CHECK(logic.status() == neurostrike::PuzzleStatus::Lost);
}

void testSaveLoadAndCorruptedFallback() {
    const std::filesystem::path tmpDir = std::filesystem::temp_directory_path() / "neurostrike_test_saves";
    std::filesystem::create_directories(tmpDir);
    const std::string savePath = (tmpDir / "test_save.json").string();
    const std::string corruptPath = (tmpDir / "corrupt_save.json").string();

    // Missing save -> returns false, clean defaults, no crash
    neurostrike::SaveData missing;
    TEST_CHECK(!neurostrike::SaveManager::load((tmpDir / "does_not_exist.json").string(), missing));
    TEST_CHECK(missing.currentLevel == 1);
    TEST_CHECK(missing.unlockedUpgrades.empty());

    // Round-trip save & load
    neurostrike::SaveData out;
    out.currentLevel = 2;
    out.unlockedUpgrades.insert("max_health");
    out.usedQuestionIds.insert("arith_t1_0");
    TEST_CHECK(neurostrike::SaveManager::save(savePath, out));

    neurostrike::SaveData loaded;
    TEST_CHECK(neurostrike::SaveManager::load(savePath, loaded));
    TEST_CHECK(loaded.currentLevel == 2);
    TEST_CHECK(loaded.unlockedUpgrades.count("max_health") == 1);
    TEST_CHECK(loaded.usedQuestionIds.count("arith_t1_0") == 1);

    // Corrupted JSON -> returns false, clean defaults, no crash
    {
        std::ofstream bad(corruptPath, std::ios::trunc);
        bad << "{ this is not valid json !!!";
    }
    neurostrike::SaveData recovered;
    TEST_CHECK(!neurostrike::SaveManager::load(corruptPath, recovered));
    TEST_CHECK(recovered.currentLevel == 1);
    TEST_CHECK(recovered.unlockedUpgrades.empty());

    // Upgrade stat application
    neurostrike::CombatConfig cfg;
    cfg.playerMaxHealth = 100;
    cfg.playerMaxAmmo = 24;
    neurostrike::CombatSystem combat;
    combat.init(cfg, {}, 48);
    combat.applyUpgrade("max_health");
    combat.applyUpgrade("ammo_capacity");
    TEST_CHECK(combat.player().maxHealth == 130);
    TEST_CHECK(combat.player().maxAmmo == 36);

    std::filesystem::remove_all(tmpDir);
}

}  // namespace

int main() {
    testArithmeticAndNonRepeatingRetry();
    testCipherWinLoseTimeout();
    testLogicGridBankAndAnswers();
    testSaveLoadAndCorruptedFallback();
    std::cout << "All Milestone 5 upgrade puzzle and save/load tests passed!\n";
    return 0;
}
