#include "puzzle/FrequencyTuningPuzzle.hpp"

#include <algorithm>
#include <cmath>

namespace neurostrike {

void FrequencyTuningPuzzle::configure(float timerLimit) {
    configuredTimer_ = std::max(8.0f, timerLimit);
}

void FrequencyTuningPuzzle::start(int difficulty) {
    const int tier = std::clamp(difficulty, 1, 3);
    totalTime_ = std::max(12.0f, configuredTimer_ - static_cast<float>(tier - 1) * 2.5f);
    remainingTime_ = totalTime_;
    tolerance_ = std::max(0.05f, 0.09f - static_cast<float>(tier - 1) * 0.015f);
    status_ = PuzzleStatus::InProgress;
    selectedBar_ = 0;

    values_ = {0.20f, 0.80f, 0.25f};
    if (tier == 1) {
        targets_ = {0.70f, 0.30f, 0.65f};
    } else if (tier == 2) {
        targets_ = {0.62f, 0.35f, 0.78f};
    } else {
        targets_ = {0.82f, 0.22f, 0.58f};
    }
}

void FrequencyTuningPuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }

    if (input.key == PuzzleKey::Left) selectedBar_ = (selectedBar_ + 2) % 3;
    if (input.key == PuzzleKey::Right) selectedBar_ = (selectedBar_ + 1) % 3;

    if (input.key == PuzzleKey::Up) {
        values_[static_cast<size_t>(selectedBar_)] =
            std::min(0.95f, values_[static_cast<size_t>(selectedBar_)] + 0.08f);
        checkAligned();
        return;
    }
    if (input.key == PuzzleKey::Down) {
        values_[static_cast<size_t>(selectedBar_)] =
            std::max(0.05f, values_[static_cast<size_t>(selectedBar_)] - 0.08f);
        checkAligned();
        return;
    }

    if (input.clicked) {
        constexpr int kBarW = 70;
        constexpr int kGap = 45;
        constexpr int kStartX = (kPanelW - (3 * kBarW + 2 * kGap)) / 2;
        constexpr int kTopY = 105;
        constexpr int kBarH = 160;
        for (int i = 0; i < 3; ++i) {
            const int bx = kStartX + i * (kBarW + kGap);
            if (input.clickX >= bx && input.clickX <= bx + kBarW &&
                input.clickY >= kTopY && input.clickY <= kTopY + kBarH) {
                selectedBar_ = i;
                const float ratio = 1.0f - static_cast<float>(input.clickY - kTopY) / static_cast<float>(kBarH);
                values_[static_cast<size_t>(i)] = std::clamp(ratio, 0.05f, 0.95f);
                checkAligned();
                return;
            }
        }
    }
}

void FrequencyTuningPuzzle::checkAligned() {
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(values_[static_cast<size_t>(i)] - targets_[static_cast<size_t>(i)]) > tolerance_) {
            return;
        }
    }
    status_ = PuzzleStatus::Won;
}

void FrequencyTuningPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
