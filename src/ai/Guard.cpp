#include "ai/Guard.hpp"
#include "ai/los.h"

#include <algorithm>
#include <cmath>

namespace neurostrike {

namespace {

constexpr float kPi = 3.14159265358979323846f;

float normalizeAngle(float angle) {
    while (angle > kPi) angle -= 2.0f * kPi;
    while (angle < -kPi) angle += 2.0f * kPi;
    return angle;
}

}  // namespace

void Guard::init(const GuardSpawnDef& def, int tileSize, int maxHealth) {
    const float ts = static_cast<float>(tileSize);
    rect_.w = ts * 0.58f;
    rect_.h = ts * 0.58f;

    baseSpeed_ = def.speed;
    visionRange_ = def.visionRange;
    halfFovRad_ = (def.visionFovDeg * 0.5f) * (kPi / 180.0f);
    maxHealth_ = std::max(1, maxHealth);
    health_ = maxHealth_;
    hitFlashTimer_ = 0.0f;
    fireCooldown_ = 0.35f;

    patrolWorld_.clear();
    for (const Vec2& tile : def.patrolTiles) {
        patrolWorld_.push_back(Vec2{(tile.x + 0.5f) * ts, (tile.y + 0.5f) * ts});
    }
    if (patrolWorld_.empty()) {
        patrolWorld_.push_back(Vec2{1.5f * ts, 1.5f * ts});
    }

    const Vec2 start = patrolWorld_.front();
    rect_.x = start.x - rect_.w * 0.5f;
    rect_.y = start.y - rect_.h * 0.5f;
    patrolIndex_ = (patrolWorld_.size() > 1) ? 1 : 0;
    currentPath_.clear();
    hasInvestigateTarget_ = false;
    repathTimer_ = 0.0f;
    lastProgressPos_ = start;
    stuckTimer_ = 0.0f;
}

void Guard::takeDamage(int amount) {
    if (amount <= 0) {
        return;
    }
    health_ = std::max(0, health_ - amount);
    hitFlashTimer_ = 0.12f;
}

void Guard::forceCombat(Vec2 targetPlayerCenter) {
    fsm_.forceCombat();
    lastKnownPlayer_ = targetPlayerCenter;
    hasInvestigateTarget_ = true;
    repathTimer_ = 0.0f;
}

void Guard::update(float dt, const NS_TileGrid& grid, Vec2 playerCenter, float playerSoundRadius) {
    hitFlashTimer_ = std::max(0.0f, hitFlashTimer_ - dt);
    fireCooldown_ = std::max(0.0f, fireCooldown_ - dt);

    const Vec2 pos = center();
    const bool seesPlayer =
        ns_is_in_vision_cone(&grid, pos.x, pos.y, facingRad_, halfFovRad_, visionRange_,
                             playerCenter.x, playerCenter.y) != 0;

    const float dx = playerCenter.x - pos.x;
    const float dy = playerCenter.y - pos.y;
    const float distSq = dx * dx + dy * dy;
    const bool hearsPlayer = (playerSoundRadius > 0.0f) && (distSq <= playerSoundRadius * playerSoundRadius);

    fsm_.update(dt, seesPlayer, hearsPlayer);

    if (seesPlayer || hearsPlayer) {
        lastKnownPlayer_ = playerCenter;
        hasInvestigateTarget_ = true;
    }

    repathTimer_ = std::max(0.0f, repathTimer_ - dt);

    if (fsm_.state() == AlertState::Idle) {
        hasInvestigateTarget_ = false;
        if (patrolWorld_.size() > 1) {
            if (currentPath_.empty()) {
                currentPath_ = Pathfinder::findPath(grid, pos, patrolWorld_[patrolIndex_]);
                if (currentPath_.empty()) {
                    patrolIndex_ = (patrolIndex_ + 1) % patrolWorld_.size();
                }
            }
            followPath(dt, grid, 1.0f);
            if (currentPath_.empty()) {
                patrolIndex_ = (patrolIndex_ + 1) % patrolWorld_.size();
            }
        }
    } else {
        if (seesPlayer) {
            rotateToward(std::atan2(dy, dx), dt);
        }
        if (hasInvestigateTarget_ && repathTimer_ <= 0.0f) {
            currentPath_ = Pathfinder::findPath(grid, pos, lastKnownPlayer_);
            repathTimer_ = 0.35f;
        }
        const float speedScale = (fsm_.state() == AlertState::Combat) ? 1.35f
                                 : (fsm_.state() == AlertState::Alert) ? 1.15f
                                                                       : 0.75f;
        followPath(dt, grid, speedScale);
    }
}

void Guard::followPath(float dt, const NS_TileGrid& grid, float speedScale) {
    if (currentPath_.empty()) {
        return;
    }

    const Vec2 pos = center();
    const Vec2 target = currentPath_.front();
    const float dx = target.x - pos.x;
    const float dy = target.y - pos.y;
    const float dist = std::sqrt(dx * dx + dy * dy);

    if (dist < 6.0f) {
        currentPath_.erase(currentPath_.begin());
        return;
    }

    const float targetAngle = std::atan2(dy, dx);
    rotateToward(targetAngle, dt);

    const float step = std::min(dist, baseSpeed_ * speedScale * dt);
    const float vx = (dx / dist) * step;
    const float vy = (dy / dist) * step;
    rect_ = ns_move_with_wall_slide(&grid, rect_, vx, vy);

    // Stuck-guard safeguard: if progress stalls for > 0.75 s, force A* repath
    const Vec2 after = center();
    const float movedSq = (after.x - lastProgressPos_.x) * (after.x - lastProgressPos_.x) +
                          (after.y - lastProgressPos_.y) * (after.y - lastProgressPos_.y);
    if (movedSq > 16.0f) {
        lastProgressPos_ = after;
        stuckTimer_ = 0.0f;
    } else {
        stuckTimer_ += dt;
        if (stuckTimer_ > 0.75f) {
            currentPath_.clear();
            repathTimer_ = 0.0f;
            stuckTimer_ = 0.0f;
            lastProgressPos_ = after;
        }
    }
}

void Guard::rotateToward(float targetRad, float dt) {
    const float diff = normalizeAngle(targetRad - facingRad_);
    const float maxTurn = 6.0f * dt;
    if (std::fabs(diff) <= maxTurn) {
        facingRad_ = targetRad;
    } else {
        facingRad_ = normalizeAngle(facingRad_ + ((diff > 0.0f) ? maxTurn : -maxTurn));
    }
}

}  // namespace neurostrike
