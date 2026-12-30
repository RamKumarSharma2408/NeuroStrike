#pragma once

namespace neurostrike {

enum class AlertState {
    Idle,
    Suspicious,
    Alert,
    Combat
};

/**
 * Finite state machine driving guard detection escalation and decay.
 * Pure logic (no SDL) for headless unit testing.
 */
class AlertFSM {
public:
    void update(float dt, bool seesPlayer, bool hearsPlayer);
    void forceCombat();

    AlertState state() const { return state_; }
    float alertLevel() const { return alertLevel_; }
    float exposureTime() const { return exposureTimer_; }

private:
    void syncStateFromLevel();

    AlertState state_ = AlertState::Idle;
    float alertLevel_ = 0.0f;      // Normalized [0.0, 1.0]
    float exposureTimer_ = 0.0f;   // Continuous time player is in vision cone
    float evadeGraceTimer_ = 0.0f; // Brief hold before alert starts decaying
};

}  // namespace neurostrike
