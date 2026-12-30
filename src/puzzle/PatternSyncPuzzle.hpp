#pragma once

#include "puzzle/Puzzle.hpp"

namespace neurostrike {

/**
 * Timed pattern-sync minigame: press Space or click when the moving bar
 * aligns inside the target sync zone.
 */
class PatternSyncPuzzle : public Puzzle {
public:
    static constexpr int kPanelW = 520;
    static constexpr int kPanelH = 300;

    void configure(int requiredHits, float barSpeed, float zoneWidth, float timerLimit);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::PatternSync; }
    std::string title() const override { return "PATTERN SYNC"; }
    std::string instructions() const override {
        return "PRESS SPACE OR CLICK WHEN MARKER ENTERS GREEN ZONE";
    }

    float cursorPos() const { return cursorPos_; }
    float zoneStart() const { return zoneStart_; }
    float zoneEnd() const { return zoneStart_ + zoneWidth_; }
    int hits() const { return hits_; }
    int requiredHits() const { return requiredHits_; }
    int mistakes() const { return mistakes_; }
    int maxMistakes() const { return maxMistakes_; }

private:
    void attemptSync();

    int configuredHits_ = 3;
    float configuredSpeed_ = 1.15f;
    float configuredZoneWidth_ = 0.22f;
    float configuredTimer_ = 16.0f;

    float totalTime_ = 16.0f;
    float remainingTime_ = 16.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;

    float cursorPos_ = 0.0f;
    float direction_ = 1.0f;
    float speed_ = 1.15f;
    float zoneStart_ = 0.38f;
    float zoneWidth_ = 0.22f;

    int hits_ = 0;
    int requiredHits_ = 3;
    int mistakes_ = 0;
    int maxMistakes_ = 2;
};

}  // namespace neurostrike
