#pragma once

#include <string>

namespace neurostrike {

enum class PuzzleStatus {
    InProgress,
    Won,
    Lost,
    TimedOut
};

enum class MissionPuzzleType {
    WireMatch,
    CircuitReroute,
    PatternSync
};

enum class PuzzleKey {
    None,
    Up,
    Down,
    Left,
    Right,
    Action,  // Space / Enter
    Num1,
    Num2,
    Num3,
    Num4
};

struct PuzzleInput {
    bool clicked = false;
    int clickX = 0;  // Coordinates relative to puzzle panel top-left (0..panelW, 0..panelH)
    int clickY = 0;
    PuzzleKey key = PuzzleKey::None;
};

/**
 * Common interface for all mission and upgrade puzzles.
 * Kept SDL-free so answer checking and timers can be unit-tested headlessly.
 */
class Puzzle {
public:
    virtual ~Puzzle() = default;

    virtual void start(int difficulty) = 0;
    virtual void handleInput(const PuzzleInput& input) = 0;
    virtual void update(float dt) = 0;
    virtual PuzzleStatus status() const = 0;

    virtual float remainingTime() const = 0;
    virtual float totalTime() const = 0;
    virtual void setRemainingTime(float seconds) = 0;

    virtual MissionPuzzleType type() const = 0;
    virtual std::string title() const = 0;
    virtual std::string instructions() const = 0;
};

}  // namespace neurostrike
