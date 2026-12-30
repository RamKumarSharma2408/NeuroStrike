#include "puzzle/CircuitReroutePuzzle.hpp"

#include <algorithm>
#include <queue>

namespace neurostrike {

int CircuitReroutePuzzle::rotateMaskCW(int mask, int steps) {
    int m = mask;
    const int s = ((steps % 4) + 4) % 4;
    for (int i = 0; i < s; ++i) {
        int next = 0;
        if (m & North) next |= East;
        if (m & East) next |= South;
        if (m & South) next |= West;
        if (m & West) next |= North;
        m = next;
    }
    return m;
}

void CircuitReroutePuzzle::configure(float timerLimit) {
    configuredTimer_ = std::max(5.0f, timerLimit);
}

void CircuitReroutePuzzle::start(int difficulty) {
    totalTime_ = std::max(10.0f, configuredTimer_ - static_cast<float>(difficulty - 1) * 3.0f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;
    cursorX_ = 0;
    cursorY_ = 1;

    // Guaranteed solvable path:
    // (0,1)[W|E] -> (1,1)[W|S] -> (1,2)[N|E] -> (2,2)[W|E] -> (3,2)[W|E]
    baseMasks_ = {
        East | South,  East | West,   South | West,  North | South,
        West | East,   West | South,  North | East,  North | West,
        North | East,  North | East,  West | East,   West | East,
        East | West,   North | South, North | West,  East | South
    };

    // Scramble rotations deterministically so the puzzle starts unsolved
    rotations_ = {
        1, 2, 1, 3,
        1, 2, 3, 1,
        2, 1, 1, 3,
        1, 2, 3, 1
    };

    if (checkConnected()) {
        rotations_[1 * kGridSize + 0] = 2;
    }
}

void CircuitReroutePuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }

    if (input.key == PuzzleKey::Left) cursorX_ = std::max(0, cursorX_ - 1);
    if (input.key == PuzzleKey::Right) cursorX_ = std::min(kGridSize - 1, cursorX_ + 1);
    if (input.key == PuzzleKey::Up) cursorY_ = std::max(0, cursorY_ - 1);
    if (input.key == PuzzleKey::Down) cursorY_ = std::min(kGridSize - 1, cursorY_ + 1);

    if (input.key == PuzzleKey::Action) {
        rotateTile(cursorX_, cursorY_);
        return;
    }

    if (input.clicked) {
        constexpr int kCellSize = 56;
        constexpr int kStartX = (kPanelW - kGridSize * kCellSize) / 2;
        constexpr int kStartY = 98;
        const int gx = (input.clickX - kStartX) / kCellSize;
        const int gy = (input.clickY - kStartY) / kCellSize;
        if (input.clickX >= kStartX && input.clickY >= kStartY &&
            gx >= 0 && gx < kGridSize && gy >= 0 && gy < kGridSize) {
            cursorX_ = gx;
            cursorY_ = gy;
            rotateTile(gx, gy);
        }
    }
}

void CircuitReroutePuzzle::rotateTile(int x, int y) {
    if (x < 0 || x >= kGridSize || y < 0 || y >= kGridSize) {
        return;
    }
    const size_t idx = static_cast<size_t>(y * kGridSize + x);
    rotations_[idx] = (rotations_[idx] + 1) % 4;
    if (checkConnected()) {
        status_ = PuzzleStatus::Won;
    }
}

int CircuitReroutePuzzle::cellMask(int x, int y) const {
    const size_t idx = static_cast<size_t>(y * kGridSize + x);
    return rotateMaskCW(baseMasks_[idx], rotations_[idx]);
}

bool CircuitReroutePuzzle::checkConnected() const {
    // Source enters West side of (0, 1); sink exits East side of (3, 2).
    if ((cellMask(0, 1) & West) == 0) {
        return false;
    }

    std::array<bool, kGridSize * kGridSize> visited{};
    std::queue<std::pair<int, int>> q;
    q.push({0, 1});
    visited[1 * kGridSize + 0] = true;

    struct DirStep {
        int dx;
        int dy;
        int outBit;
        int inBit;
    };
    constexpr DirStep steps[4] = {
        {0, -1, North, South},
        {1, 0, East, West},
        {0, 1, South, North},
        {-1, 0, West, East}
    };

    while (!q.empty()) {
        const auto [cx, cy] = q.front();
        q.pop();

        const int mask = cellMask(cx, cy);
        if (cx == 3 && cy == 2 && (mask & East) != 0) {
            return true;
        }

        for (const auto& s : steps) {
            if ((mask & s.outBit) == 0) {
                continue;
            }
            const int nx = cx + s.dx;
            const int ny = cy + s.dy;
            if (nx < 0 || nx >= kGridSize || ny < 0 || ny >= kGridSize) {
                continue;
            }
            const size_t nIdx = static_cast<size_t>(ny * kGridSize + nx);
            if (!visited[nIdx] && (cellMask(nx, ny) & s.inBit) != 0) {
                visited[nIdx] = true;
                q.push({nx, ny});
            }
        }
    }
    return false;
}

void CircuitReroutePuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
