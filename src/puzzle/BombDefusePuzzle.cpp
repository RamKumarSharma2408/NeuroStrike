#include "puzzle/BombDefusePuzzle.hpp"

#include <algorithm>

namespace neurostrike {

void BombDefusePuzzle::configure(float timerLimit) {
    configuredTimer_ = std::max(8.0f, timerLimit);
}

void BombDefusePuzzle::start(int difficulty) {
    const int tier = std::clamp(difficulty, 1, 3);
    totalTime_ = std::max(10.0f, configuredTimer_ - static_cast<float>(tier - 1) * 2.0f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;
    cut_ = {false, false, false, false};
    cutCount_ = 0;

    if (tier == 1) {
        expectedOrder_ = {1, 3, 0, 2};
        ruleText_ = "ORDER: 2(BLUE) -> 4(GREEN) -> 1(RED) -> 3(GOLD)";
    } else if (tier == 2) {
        expectedOrder_ = {2, 0, 3, 1};
        ruleText_ = "ORDER: 3(GOLD) -> 1(RED) -> 4(GREEN) -> 2(BLUE)";
    } else {
        expectedOrder_ = {3, 2, 1, 0};
        ruleText_ = "CUT REVERSE ORDER: 4 -> 3 -> 2 -> 1";
    }
}

void BombDefusePuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }

    if (input.key == PuzzleKey::Num1) { cutWire(0); return; }
    if (input.key == PuzzleKey::Num2) { cutWire(1); return; }
    if (input.key == PuzzleKey::Num3) { cutWire(2); return; }
    if (input.key == PuzzleKey::Num4) { cutWire(3); return; }

    if (input.clicked) {
        constexpr int kStartY = 128;
        constexpr int kRowH = 44;
        for (int i = 0; i < 4; ++i) {
            const int ry = kStartY + i * kRowH;
            if (input.clickX >= 40 && input.clickX <= kPanelW - 40 &&
                input.clickY >= ry && input.clickY <= ry + 34) {
                cutWire(i);
                return;
            }
        }
    }
}

void BombDefusePuzzle::cutWire(int wireIdx) {
    if (wireIdx < 0 || wireIdx >= 4 || cut_[static_cast<size_t>(wireIdx)]) {
        return;
    }
    if (expectedOrder_[static_cast<size_t>(cutCount_)] == wireIdx) {
        cut_[static_cast<size_t>(wireIdx)] = true;
        ++cutCount_;
        if (cutCount_ >= 4) {
            status_ = PuzzleStatus::Won;
        }
    } else {
        status_ = PuzzleStatus::Lost;
    }
}

void BombDefusePuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
