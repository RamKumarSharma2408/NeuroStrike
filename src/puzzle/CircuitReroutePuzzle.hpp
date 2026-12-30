#pragma once

#include "puzzle/Puzzle.hpp"

#include <array>

namespace neurostrike {

/**
 * 4x4 rotatable circuit-reroute minigame.
 * Connect the West source at (0, 1) to the East sink at (3, 2).
 */
class CircuitReroutePuzzle : public Puzzle {
public:
    static constexpr int kGridSize = 4;
    static constexpr int kPanelW = 520;
    static constexpr int kPanelH = 380;

    enum DirMask {
        North = 1,
        East = 2,
        South = 4,
        West = 8
    };

    void configure(float timerLimit);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::CircuitReroute; }
    std::string title() const override { return "CIRCUIT REROUTE"; }
    std::string instructions() const override {
        return "CLICK TILES (OR ARROWS+SPACE) TO CONNECT LEFT IN TO RIGHT OUT";
    }

    int cellMask(int x, int y) const;
    int cursorX() const { return cursorX_; }
    int cursorY() const { return cursorY_; }

    // Exposed for solvability unit tests
    void rotateTile(int x, int y);
    bool checkConnected() const;

private:
    static int rotateMaskCW(int mask, int steps);

    float configuredTimer_ = 25.0f;
    float totalTime_ = 25.0f;
    float remainingTime_ = 25.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;

    std::array<int, kGridSize * kGridSize> baseMasks_{};
    std::array<int, kGridSize * kGridSize> rotations_{};
    int cursorX_ = 0;
    int cursorY_ = 1;
};

}  // namespace neurostrike
