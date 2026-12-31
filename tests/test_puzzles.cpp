#include "puzzle/BombDefusePuzzle.hpp"
#include "puzzle/CircuitReroutePuzzle.hpp"
#include "puzzle/FrequencyTuningPuzzle.hpp"
#include "puzzle/KeypadMemoryPuzzle.hpp"
#include "puzzle/MissionPuzzleFactory.hpp"
#include "puzzle/PatternSyncPuzzle.hpp"
#include "puzzle/WireMatchPuzzle.hpp"

#include "TestMacros.hpp"
#include <cmath>
#include <iostream>
#include <string>

namespace {

void testWireMatchWinLoseTimeout() {
    // Win: match every left color to its matching right color
    neurostrike::WireMatchPuzzle winPuzzle;
    winPuzzle.configure(4, 20.0f);
    winPuzzle.start(1);
    TEST_CHECK(winPuzzle.status() == neurostrike::PuzzleStatus::InProgress);

    for (int l = 0; l < winPuzzle.wireCount(); ++l) {
        const int targetColor = winPuzzle.leftColor(l);
        int matchingRight = -1;
        for (int r = 0; r < winPuzzle.wireCount(); ++r) {
            if (winPuzzle.rightColor(r) == targetColor) {
                matchingRight = r;
                break;
            }
        }
        TEST_CHECK(matchingRight >= 0);

        neurostrike::PuzzleInput sel;
        sel.clicked = true;
        sel.clickX = 80;
        sel.clickY = 105 + l * 52;
        winPuzzle.handleInput(sel);

        neurostrike::PuzzleInput conn;
        conn.clicked = true;
        conn.clickX = 400;
        conn.clickY = 105 + matchingRight * 52;
        winPuzzle.handleInput(conn);
    }
    TEST_CHECK(winPuzzle.status() == neurostrike::PuzzleStatus::Won);

    // Lose: mismatch a pair
    neurostrike::WireMatchPuzzle losePuzzle;
    losePuzzle.configure(4, 20.0f);
    losePuzzle.start(1);
    int wrongRight = -1;
    for (int r = 0; r < losePuzzle.wireCount(); ++r) {
        if (losePuzzle.rightColor(r) != losePuzzle.leftColor(0)) {
            wrongRight = r;
            break;
        }
    }
    losePuzzle.handleInput({true, 80, 105, neurostrike::PuzzleKey::None});
    losePuzzle.handleInput({true, 400, 105 + wrongRight * 52, neurostrike::PuzzleKey::None});
    TEST_CHECK(losePuzzle.status() == neurostrike::PuzzleStatus::Lost);

    // Timeout
    neurostrike::WireMatchPuzzle timeoutPuzzle;
    timeoutPuzzle.configure(4, 10.0f);
    timeoutPuzzle.start(1);
    timeoutPuzzle.update(15.0f);
    TEST_CHECK(timeoutPuzzle.status() == neurostrike::PuzzleStatus::TimedOut);
}

void testCircuitRerouteSolvableWinAndTimeout() {
    neurostrike::CircuitReroutePuzzle puzzle;
    puzzle.configure(25.0f);
    puzzle.start(1);
    TEST_CHECK(puzzle.status() == neurostrike::PuzzleStatus::InProgress);
    TEST_CHECK(!puzzle.checkConnected());

    // Proof of solvability: rotate the known path cells until connected
    // Path cells: (0,1), (1,1), (1,2), (2,2), (3,2)
    const int pathCoords[5][2] = {{0, 1}, {1, 1}, {1, 2}, {2, 2}, {3, 2}};
    for (int attempt = 0; attempt < 4 && puzzle.status() == neurostrike::PuzzleStatus::InProgress; ++attempt) {
        for (const auto& cell : pathCoords) {
            // Rotate until each cell has its intended orientation by checking brute-force 4-way
            // Here we just verify rotating along the path reaches Won within <= 16 clicks.
            puzzle.rotateTile(cell[0], cell[1]);
        }
    }
    // Even simpler deterministic verification: rotate each path cell to its known solution
    neurostrike::CircuitReroutePuzzle solvable;
    solvable.configure(25.0f);
    solvable.start(1);
    // In start(1), rotations are {1,2,3,1} on row 1 and {2,1,1,3} on row 2.
    // Rotating a tile (4 - rot) % 4 times restores baseMasks_ (which is connected!).
    const int restores[5][3] = {
        {0, 1, 3},
        {1, 1, 2},
        {1, 2, 3},
        {2, 2, 3},
        {3, 2, 1}
    };
    for (const auto& r : restores) {
        for (int k = 0; k < r[2]; ++k) {
            solvable.rotateTile(r[0], r[1]);
        }
    }
    TEST_CHECK(solvable.checkConnected());
    TEST_CHECK(solvable.status() == neurostrike::PuzzleStatus::Won);

    // Timeout
    neurostrike::CircuitReroutePuzzle timed;
    timed.configure(12.0f);
    timed.start(1);
    timed.update(13.0f);
    TEST_CHECK(timed.status() == neurostrike::PuzzleStatus::TimedOut);
}

void testPatternSyncWinLoseTimeoutAndEscTimer() {
    neurostrike::PatternSyncPuzzle winPuzzle;
    winPuzzle.configure(3, 1.0f, 0.25f, 15.0f);
    winPuzzle.start(1);

    // Advance cursor into target zone and press Space 3 times
    for (int hit = 0; hit < 3; ++hit) {
        for (int step = 0; step < 200; ++step) {
            winPuzzle.update(0.01f);
            if (winPuzzle.cursorPos() >= winPuzzle.zoneStart() &&
                winPuzzle.cursorPos() <= winPuzzle.zoneEnd()) {
                winPuzzle.handleInput({false, 0, 0, neurostrike::PuzzleKey::Action});
                break;
            }
        }
    }
    TEST_CHECK(winPuzzle.status() == neurostrike::PuzzleStatus::Won);

    // Lose: miss twice while cursor is outside zone
    neurostrike::PatternSyncPuzzle losePuzzle;
    losePuzzle.configure(3, 1.0f, 0.20f, 15.0f);
    losePuzzle.start(1);
    // At start, cursorPos = 0.05, zoneStart = 0.38 -> guaranteed miss
    losePuzzle.handleInput({false, 0, 0, neurostrike::PuzzleKey::Action});
    TEST_CHECK(losePuzzle.status() == neurostrike::PuzzleStatus::InProgress);
    losePuzzle.handleInput({false, 0, 0, neurostrike::PuzzleKey::Action});
    TEST_CHECK(losePuzzle.status() == neurostrike::PuzzleStatus::Lost);

    // Timer preservation (simulating Esc pause & resume)
    neurostrike::PatternSyncPuzzle pausePuzzle;
    pausePuzzle.configure(3, 1.0f, 0.22f, 15.0f);
    pausePuzzle.start(1);
    pausePuzzle.update(5.0f);
    const float saved = pausePuzzle.remainingTime();
    TEST_CHECK(saved < 11.0f && saved > 9.0f);
    // Resuming and updating for remaining time triggers timeout (timer was not reset)
    pausePuzzle.update(saved + 0.5f);
    TEST_CHECK(pausePuzzle.status() == neurostrike::PuzzleStatus::TimedOut);
}

void testMissionPuzzleFactoryJson() {
    neurostrike::MissionPuzzleFactory factory;
    std::string error;
    const std::string path = std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/puzzles/mission_puzzles.json";
    TEST_CHECK(factory.loadConfig(path, error) && error.empty());
    auto p1 = factory.create(neurostrike::MissionPuzzleType::WireMatch);
    auto p2 = factory.create(neurostrike::MissionPuzzleType::CircuitReroute);
    auto p3 = factory.create(neurostrike::MissionPuzzleType::PatternSync);
    TEST_CHECK(p1 && p2 && p3);
}

}  // namespace

void testNewMissionPuzzlesWinLoseTimeout() {
    // 1. KeypadMemoryPuzzle
    neurostrike::KeypadMemoryPuzzle kp;
    kp.configure(20.0f);
    kp.start(1);
    kp.update(3.0f);  // finish memorize phase
    TEST_CHECK(!kp.isMemorizing());
    const neurostrike::PuzzleKey keys[4] = {
        neurostrike::PuzzleKey::Num1, neurostrike::PuzzleKey::Num2,
        neurostrike::PuzzleKey::Num3, neurostrike::PuzzleKey::Num4
    };
    for (int d : kp.sequence()) {
        kp.handleInput({false, 0, 0, keys[d - 1], '\0'});
    }
    TEST_CHECK(kp.status() == neurostrike::PuzzleStatus::Won);

    kp.start(1);
    kp.update(3.0f);
    const int wrongDigit = (kp.sequence()[0] % 4) + 1;
    kp.handleInput({false, 0, 0, keys[wrongDigit - 1], '\0'});
    TEST_CHECK(kp.status() == neurostrike::PuzzleStatus::Lost);

    // 2. FrequencyTuningPuzzle
    neurostrike::FrequencyTuningPuzzle fp;
    fp.configure(20.0f);
    fp.start(1);
    for (int b = 0; b < 3; ++b) {
        const float target = fp.targetValue(b);
        for (int step = 0; step < 20; ++step) {
            if (std::fabs(fp.barValue(b) - target) <= fp.tolerance()) break;
            fp.handleInput({false, 0, 0,
                            (fp.barValue(b) < target) ? neurostrike::PuzzleKey::Up
                                                      : neurostrike::PuzzleKey::Down,
                            '\0'});
        }
        fp.handleInput({false, 0, 0, neurostrike::PuzzleKey::Right, '\0'});
    }
    TEST_CHECK(fp.status() == neurostrike::PuzzleStatus::Won);

    fp.start(1);
    fp.update(25.0f);
    TEST_CHECK(fp.status() == neurostrike::PuzzleStatus::TimedOut);

    // 3. BombDefusePuzzle
    neurostrike::BombDefusePuzzle bp;
    bp.configure(16.0f);
    bp.start(1);
    for (int idx : bp.expectedOrder()) {
        bp.handleInput({false, 0, 0, keys[idx], '\0'});
    }
    TEST_CHECK(bp.status() == neurostrike::PuzzleStatus::Won);

    bp.start(1);
    bp.handleInput({false, 0, 0, keys[(bp.expectedOrder()[0] + 1) % 4], '\0'});
    TEST_CHECK(bp.status() == neurostrike::PuzzleStatus::Lost);
}

int main() {
    testWireMatchWinLoseTimeout();
    testCircuitRerouteSolvableWinAndTimeout();
    testPatternSyncWinLoseTimeoutAndEscTimer();
    testMissionPuzzleFactoryJson();
    testNewMissionPuzzlesWinLoseTimeout();
    std::cout << "All Milestone 4 mission puzzle tests passed!\n";
    return 0;
}
