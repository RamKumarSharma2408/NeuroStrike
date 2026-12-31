#pragma once

#include "puzzle/Puzzle.hpp"

#include <array>

namespace neurostrike {

/**
 * Tune 3 signal bars to match the target frequency markers.
 */
class FrequencyTuningPuzzle : public Puzzle {
public:
    static constexpr int kPanelW = 520;
    static constexpr int kPanelH = 340;

    void configure(float timerLimit);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::FrequencyTuning; }
    std::string title() const override { return "FREQUENCY TUNING"; }
    std::string instructions() const override {
        return "LEFT/RIGHT: SELECT BAR  UP/DOWN: TUNE TO GREEN MARKER";
    }

    int selectedBar() const { return selectedBar_; }
    float barValue(int idx) const { return values_.at(static_cast<size_t>(idx)); }
    float targetValue(int idx) const { return targets_.at(static_cast<size_t>(idx)); }
    float tolerance() const { return tolerance_; }

private:
    void checkAligned();

    float configuredTimer_ = 22.0f;
    float totalTime_ = 22.0f;
    float remainingTime_ = 22.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;

    std::array<float, 3> values_{0.2f, 0.5f, 0.8f};
    std::array<float, 3> targets_{0.7f, 0.3f, 0.6f};
    float tolerance_ = 0.08f;
    int selectedBar_ = 0;
};

}  // namespace neurostrike
