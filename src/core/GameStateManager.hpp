#pragma once

namespace neurostrike {

enum class GameState {
    Explore,
    Combat,
    TacticalPause,
    UpgradePuzzle
};

enum class ScreenMode {
    Splash,
    MainMenu,
    Credits,
    Briefing,
    Playing,
    Paused,
    LevelComplete,
    CampaignComplete,
    Dead
};

/**
 * Coordinates top-level screen mode and active gameplay state (one drives at a time).
 */
class GameStateManager {
public:
    void setState(GameState state) { state_ = state; }
    GameState state() const { return state_; }

    void setScreen(ScreenMode screen) { screen_ = screen; }
    ScreenMode screen() const { return screen_; }

    void setPlayerDead(bool dead) {
        playerDead_ = dead;
        if (dead) {
            screen_ = ScreenMode::Dead;
        }
    }
    bool isPlayerDead() const { return playerDead_; }

    void resetForPlay() {
        state_ = GameState::Explore;
        screen_ = ScreenMode::Playing;
        playerDead_ = false;
    }

    void reset() { resetForPlay(); }

private:
    GameState state_ = GameState::Explore;
    ScreenMode screen_ = ScreenMode::MainMenu;
    bool playerDead_ = false;
};

}  // namespace neurostrike
