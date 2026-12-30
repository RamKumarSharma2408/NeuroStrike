#include "ai/AlertFSM.hpp"

#include <algorithm>

namespace neurostrike {

/*
 * Alert FSM transitions smoothly via a normalized alert level [0, 1]:
 * - Continuous sight escalates through Suspicious -> Alert -> Combat (> 1.5 s).
 * - Sound raises suspicion/alert up to Alert without jumping straight to Combat.
 * - Evading both sight and sound decays alert back down after a short grace delay.
 */
void AlertFSM::update(float dt, bool seesPlayer, bool hearsPlayer) {
    if (dt <= 0.0f) {
        return;
    }

    if (seesPlayer) {
        exposureTimer_ += dt;
        evadeGraceTimer_ = 0.6f;
        alertLevel_ = std::min(1.0f, alertLevel_ + 0.65f * dt);
        if (exposureTimer_ > 1.5f) {
            alertLevel_ = 1.0f;
        }
    } else if (hearsPlayer) {
        exposureTimer_ = std::max(0.0f, exposureTimer_ - dt * 0.5f);
        evadeGraceTimer_ = 0.6f;
        constexpr float kMaxSoundAlert = 0.72f;
        if (alertLevel_ < kMaxSoundAlert) {
            alertLevel_ = std::min(kMaxSoundAlert, alertLevel_ + 0.45f * dt);
        }
    } else {
        exposureTimer_ = 0.0f;
        if (evadeGraceTimer_ > 0.0f) {
            evadeGraceTimer_ = std::max(0.0f, evadeGraceTimer_ - dt);
        } else {
            alertLevel_ = std::max(0.0f, alertLevel_ - 0.20f * dt);
        }
    }

    syncStateFromLevel();
}

void AlertFSM::forceCombat() {
    alertLevel_ = 1.0f;
    exposureTimer_ = 1.6f;
    evadeGraceTimer_ = 0.6f;
    state_ = AlertState::Combat;
}

void AlertFSM::syncStateFromLevel() {
    if (alertLevel_ >= 0.95f) {
        state_ = AlertState::Combat;
    } else if (alertLevel_ >= 0.60f) {
        state_ = AlertState::Alert;
    } else if (alertLevel_ >= 0.25f) {
        state_ = AlertState::Suspicious;
    } else {
        state_ = AlertState::Idle;
    }
}

}  // namespace neurostrike
