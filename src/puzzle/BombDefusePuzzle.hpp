#pragma once

#include "puzzle/Puzzle.hpp"

#include <array>
#include <string>

namespace neurostrike {

/**
 * Bomb defusal minigame: cut the 4 wires in the exact safe order shown by the rule.
 */
class BombDefusePuzzle : public Puzzle {
public:
    static constexpr int kPanelW = 540;
    static constexpr int kPanelH = 350;

    void configure(float timerLimit);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::BombDefuse; }
    std::string title() const override { return "BOMB DEFUSE"; }
    std::string instructions() const override {
        return "CUT WIRES IN SAFE ORDER (KEYS 1-4 OR CLICK)";
    }

    const std::string& ruleText() const { return ruleText_; }
    const std::array<int, 4>& expectedOrder() const { return expectedOrder_; }
    bool isCut(int wireIdx) const { return cut_[static_cast<size_t>(wireIdx)]; }
    int cutCount() const { return cutCount_; }

private:
    void cutWire(int wireIdx);

    float configuredTimer_ = 16.0f;
    float totalTime_ = 16.0f;
    float remainingTime_ = 16.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;

    std::string ruleText_;
    std::array<int, 4> expectedOrder_{2, 0, 3, 1};
    std::array<bool, 4> cut_{false, false, false, false};
    int cutCount_ = 0;
};

}  // namespace neurostrike
