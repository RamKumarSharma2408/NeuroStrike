#pragma once

namespace neurostrike {

enum class GameState {
    Explore,
    Combat,
    TacticalPause,
    UpgradePuzzle
};

/**
 * Coordinates the active top-level gameplay state (one drives at a time).
 */
class GameStateManager {
public:
    void setState(GameState state) { state_ = state; }
    GameState state() const { return state_; }

    void setPlayerDead(bool dead) { playerDead_ = dead; }
    bool isPlayerDead() const { return playerDead_; }

    void reset() {
        state_ = GameState::Explore;
        playerDead_ = false;
    }

private:
    GameState state_ = GameState::Explore;
    bool playerDead_ = false;
};

}  // namespace neurostrike
