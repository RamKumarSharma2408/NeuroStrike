#pragma once

#include "puzzle/Puzzle.hpp"

#include <array>

namespace neurostrike {

/**
 * Memorize a 4-digit sequence (1-4) shown briefly, then enter it on the keypad.
 */
class KeypadMemoryPuzzle : public Puzzle {
public:
    static constexpr int kPanelW = 500;
    static constexpr int kPanelH = 340;

    void configure(float timerLimit);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::KeypadMemory; }
    std::string title() const override { return "KEYPAD MEMORY"; }
    std::string instructions() const override {
        return isMemorizing() ? "MEMORIZE THE 4-DIGIT CODE!" : "ENTER THE CODE (KEYS 1-4 OR CLICK)";
    }

    bool isMemorizing() const { return memorizeTimer_ > 0.0f; }
    const std::array<int, 4>& sequence() const { return sequence_; }
    int enteredCount() const { return enteredCount_; }

private:
    void pressDigit(int digit);

    float configuredTimer_ = 20.0f;
    float totalTime_ = 20.0f;
    float remainingTime_ = 20.0f;
    float memorizeTimer_ = 2.2f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;

    std::array<int, 4> sequence_{1, 3, 2, 4};
    int enteredCount_ = 0;
};

}  // namespace neurostrike
