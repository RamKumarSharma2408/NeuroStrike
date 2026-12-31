#include "puzzle/KeypadMemoryPuzzle.hpp"

#include <algorithm>

namespace neurostrike {

void KeypadMemoryPuzzle::configure(float timerLimit) {
    configuredTimer_ = std::max(8.0f, timerLimit);
}

void KeypadMemoryPuzzle::start(int difficulty) {
    const int tier = std::clamp(difficulty, 1, 3);
    totalTime_ = std::max(10.0f, configuredTimer_ - static_cast<float>(tier - 1) * 2.5f);
    remainingTime_ = totalTime_;
    memorizeTimer_ = std::max(1.4f, 2.6f - static_cast<float>(tier - 1) * 0.4f);
    status_ = PuzzleStatus::InProgress;
    enteredCount_ = 0;

    sequence_ = {
        1 + (tier % 4),
        1 + ((tier + 2) % 4),
        1 + ((tier + 1) % 4),
        1 + ((tier + 3) % 4)
    };
}

void KeypadMemoryPuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress || isMemorizing()) {
        return;
    }

    if (input.key == PuzzleKey::Num1) { pressDigit(1); return; }
    if (input.key == PuzzleKey::Num2) { pressDigit(2); return; }
    if (input.key == PuzzleKey::Num3) { pressDigit(3); return; }
    if (input.key == PuzzleKey::Num4) { pressDigit(4); return; }

    if (input.clicked) {
        constexpr int kBtnW = 86;
        constexpr int kGap = 16;
        constexpr int kStartX = (kPanelW - (4 * kBtnW + 3 * kGap)) / 2;
        constexpr int kBtnY = 185;
        for (int i = 0; i < 4; ++i) {
            const int bx = kStartX + i * (kBtnW + kGap);
            if (input.clickX >= bx && input.clickX <= bx + kBtnW &&
                input.clickY >= kBtnY && input.clickY <= kBtnY + 64) {
                pressDigit(i + 1);
                return;
            }
        }
    }
}

void KeypadMemoryPuzzle::pressDigit(int digit) {
    if (enteredCount_ >= 4) {
        return;
    }
    if (sequence_[static_cast<size_t>(enteredCount_)] == digit) {
        ++enteredCount_;
        if (enteredCount_ >= 4) {
            status_ = PuzzleStatus::Won;
        }
    } else {
        status_ = PuzzleStatus::Lost;
    }
}

void KeypadMemoryPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    if (memorizeTimer_ > 0.0f) {
        memorizeTimer_ = std::max(0.0f, memorizeTimer_ - dt);
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
