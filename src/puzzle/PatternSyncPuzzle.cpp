#include "puzzle/PatternSyncPuzzle.hpp"

#include <algorithm>

namespace neurostrike {

void PatternSyncPuzzle::configure(int requiredHits, float barSpeed, float zoneWidth, float timerLimit) {
    configuredHits_ = std::max(1, requiredHits);
    configuredSpeed_ = std::max(0.3f, barSpeed);
    configuredZoneWidth_ = std::clamp(zoneWidth, 0.08f, 0.5f);
    configuredTimer_ = std::max(5.0f, timerLimit);
}

void PatternSyncPuzzle::start(int difficulty) {
    requiredHits_ = configuredHits_;
    speed_ = configuredSpeed_ + static_cast<float>(difficulty - 1) * 0.25f;
    zoneWidth_ = std::max(0.12f, configuredZoneWidth_ - static_cast<float>(difficulty - 1) * 0.03f);
    totalTime_ = std::max(8.0f, configuredTimer_ - static_cast<float>(difficulty - 1) * 2.0f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;

    cursorPos_ = 0.05f;
    direction_ = 1.0f;
    zoneStart_ = 0.38f;
    hits_ = 0;
    mistakes_ = 0;
}

void PatternSyncPuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }
    if (input.key == PuzzleKey::Action || input.clicked) {
        attemptSync();
    }
}

void PatternSyncPuzzle::attemptSync() {
    if (cursorPos_ >= zoneStart_ && cursorPos_ <= zoneStart_ + zoneWidth_) {
        ++hits_;
        if (hits_ >= requiredHits_) {
            status_ = PuzzleStatus::Won;
            return;
        }
        // Shift target zone deterministically across the bar
        const float candidates[3] = {0.16f, 0.64f, 0.40f};
        zoneStart_ = std::min(1.0f - zoneWidth_, candidates[hits_ % 3]);
    } else {
        ++mistakes_;
        if (mistakes_ >= maxMistakes_) {
            status_ = PuzzleStatus::Lost;
        }
    }
}

void PatternSyncPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }

    cursorPos_ += direction_ * speed_ * dt;
    if (cursorPos_ >= 1.0f) {
        cursorPos_ = 1.0f;
        direction_ = -1.0f;
    } else if (cursorPos_ <= 0.0f) {
        cursorPos_ = 0.0f;
        direction_ = 1.0f;
    }

    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
