#include "puzzle/WireMatchPuzzle.hpp"

#include <algorithm>

namespace neurostrike {

void WireMatchPuzzle::configure(int wireCount, float timerLimit) {
    configuredWireCount_ = std::clamp(wireCount, 3, 5);
    configuredTimer_ = std::max(5.0f, timerLimit);
}

void WireMatchPuzzle::start(int difficulty) {
    const int count = std::clamp(configuredWireCount_ + (difficulty > 2 ? 1 : 0), 3, 5);
    totalTime_ = std::max(8.0f, configuredTimer_ - static_cast<float>(difficulty - 1) * 2.5f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;
    selectedLeft_ = -1;

    leftColors_.resize(static_cast<size_t>(count));
    rightColors_.resize(static_cast<size_t>(count));
    matchedRight_.assign(static_cast<size_t>(count), -1);

    for (int i = 0; i < count; ++i) {
        leftColors_[static_cast<size_t>(i)] = i;
        // Deterministic rotation shift so pairs are never trivially aligned straight across
        rightColors_[static_cast<size_t>(i)] = (i + 1 + (difficulty % (count - 1))) % count;
    }
}

void WireMatchPuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }

    const int count = wireCount();
    if (input.key == PuzzleKey::Num1 && count >= 1) selectedLeft_ = 0;
    if (input.key == PuzzleKey::Num2 && count >= 2) selectedLeft_ = 1;
    if (input.key == PuzzleKey::Num3 && count >= 3) selectedLeft_ = 2;
    if (input.key == PuzzleKey::Num4 && count >= 4) selectedLeft_ = 3;

    if (!input.clicked) {
        return;
    }

    // Left nodes at x in [60, 140], Right nodes at x in [380, 460]
    const int startY = 105;
    const int spacingY = 52;
    for (int i = 0; i < count; ++i) {
        const int cy = startY + i * spacingY;
        if (input.clickY >= cy - 18 && input.clickY <= cy + 18) {
            if (input.clickX >= 55 && input.clickX <= 145) {
                if (matchedRight_[static_cast<size_t>(i)] == -1) {
                    selectedLeft_ = i;
                }
                return;
            }
            if (input.clickX >= 375 && input.clickX <= 465 && selectedLeft_ >= 0) {
                tryConnect(selectedLeft_, i);
                return;
            }
        }
    }
}

void WireMatchPuzzle::tryConnect(int leftIdx, int rightIdx) {
    if (leftIdx < 0 || leftIdx >= wireCount() || rightIdx < 0 || rightIdx >= wireCount()) {
        return;
    }
    if (matchedRight_[static_cast<size_t>(leftIdx)] != -1) {
        return;
    }

    if (leftColors_[static_cast<size_t>(leftIdx)] == rightColors_[static_cast<size_t>(rightIdx)]) {
        matchedRight_[static_cast<size_t>(leftIdx)] = rightIdx;
        selectedLeft_ = -1;

        const bool allMatched = std::all_of(matchedRight_.begin(), matchedRight_.end(),
                                            [](int r) { return r != -1; });
        if (allMatched) {
            status_ = PuzzleStatus::Won;
        }
    } else {
        status_ = PuzzleStatus::Lost;
    }
}

void WireMatchPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
