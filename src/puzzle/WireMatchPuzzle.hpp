#pragma once

#include "puzzle/Puzzle.hpp"

#include <vector>

namespace neurostrike {

/**
 * Wire-matching minigame: pair each left-side colour terminal to its matching right-side terminal.
 */
class WireMatchPuzzle : public Puzzle {
public:
    void configure(int wireCount, float timerLimit);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::WireMatch; }
    std::string title() const override { return "WIRE MATCH"; }
    std::string instructions() const override {
        return "CLICK LEFT NODE THEN MATCHING RIGHT NODE (OR KEYS 1-4)";
    }

    int wireCount() const { return static_cast<int>(leftColors_.size()); }
    int leftColor(int idx) const { return leftColors_.at(static_cast<size_t>(idx)); }
    int rightColor(int idx) const { return rightColors_.at(static_cast<size_t>(idx)); }
    int matchedRightForLeft(int leftIdx) const { return matchedRight_.at(static_cast<size_t>(leftIdx)); }
    int selectedLeft() const { return selectedLeft_; }

    // Panel layout constants shared with PuzzleRenderer
    static constexpr int kPanelW = 520;
    static constexpr int kPanelH = 360;

private:
    void tryConnect(int leftIdx, int rightIdx);

    int configuredWireCount_ = 4;
    float configuredTimer_ = 20.0f;
    float totalTime_ = 20.0f;
    float remainingTime_ = 20.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;

    std::vector<int> leftColors_;
    std::vector<int> rightColors_;
    std::vector<int> matchedRight_;  // -1 if unmatched, else right index
    int selectedLeft_ = -1;
};

}  // namespace neurostrike
