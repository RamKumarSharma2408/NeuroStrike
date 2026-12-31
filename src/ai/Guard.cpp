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
    archetype_ = def.archetype;
    shielded_ = (archetype_ == GuardArchetype::Boss);

    const float sizeScale = (archetype_ == GuardArchetype::Boss) ? 0.80f
                            : (archetype_ == GuardArchetype::Heavy) ? 0.68f
                                                                    : 0.58f;
    rect_.w = ts * sizeScale;
    rect_.h = ts * sizeScale;

    baseSpeed_ = def.speed;
    visionRange_ = def.visionRange;
    halfFovRad_ = (def.visionFovDeg * 0.5f) * (kPi / 180.0f);

    int hpScale = maxHealth;
    if (archetype_ == GuardArchetype::Heavy) hpScale = static_cast<int>(maxHealth * 1.8f);
    else if (archetype_ == GuardArchetype::Sniper) hpScale = static_cast<int>(maxHealth * 0.8f);
    else if (archetype_ == GuardArchetype::Drone) hpScale = static_cast<int>(maxHealth * 0.7f);
    else if (archetype_ == GuardArchetype::Boss) hpScale = maxHealth * 4;

    maxHealth_ = std::max(1, hpScale);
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
    searchTimer_ = 0.0f;
}

void Guard::takeDamage(int amount) {
    if (amount <= 0 || shielded_) {
        return;
    }
    health_ = std::max(0, health_ - amount);
    hitFlashTimer_ = 0.12f;
}

void Guard::applyKnockback(float vx, float vy, const NS_TileGrid& grid) {
    if (archetype_ == GuardArchetype::Heavy || archetype_ == GuardArchetype::Boss) {
        vx *= 0.35f;
        vy *= 0.35f;
    }
    rect_ = ns_move_with_wall_slide(&grid, rect_, vx, vy);
}

void Guard::forceCombat(Vec2 targetPlayerCenter) {
    fsm_.forceCombat();
    lastKnownPlayer_ = targetPlayerCenter;
    hasInvestigateTarget_ = true;
    repathTimer_ = 0.0f;
}

bool Guard::canBeTakedown(Vec2 playerCenter, float maxDist) const {
    if (!isAlive() || fsm_.state() == AlertState::Combat || archetype_ == GuardArchetype::Boss) {
        return false;
    }
    const Vec2 pos = center();
    const float dx = playerCenter.x - pos.x;
    const float dy = playerCenter.y - pos.y;
    const float distSq = dx * dx + dy * dy;
    if (distSq > maxDist * maxDist || distSq < 1e-4f) {
        return false;
    }
    const float dist = std::sqrt(distSq);
    const float fx = std::cos(facingRad_);
    const float fy = std::sin(facingRad_);
    const float dot = (dx / dist) * fx + (dy / dist) * fy;
    return dot < -0.15f;  // Player is behind the guard
}

void Guard::update(float dt,
                   const NS_TileGrid& grid,
                   Vec2 playerCenter,
                   float playerSoundRadius,
                   bool playerInShadow,
                   Vec2 noiseSource,
                   float noiseRadius) {
    hitFlashTimer_ = std::max(0.0f, hitFlashTimer_ - dt);
    fireCooldown_ = std::max(0.0f, fireCooldown_ - dt);

    const Vec2 pos = center();
    const float effectiveRange = playerInShadow ? (visionRange_ * 0.5f) : visionRange_;
    const bool seesPlayer =
        ns_is_in_vision_cone(&grid, pos.x, pos.y, facingRad_, halfFovRad_, effectiveRange,
                             playerCenter.x, playerCenter.y) != 0;

    const float dx = playerCenter.x - pos.x;
    const float dy = playerCenter.y - pos.y;
    const float distSq = dx * dx + dy * dy;
    const bool hearsPlayer = (playerSoundRadius > 0.0f) && (distSq <= playerSoundRadius * playerSoundRadius);

    bool hearsDecoy = false;
    if (noiseRadius > 0.0f) {
        const float ndx = noiseSource.x - pos.x;
        const float ndy = noiseSource.y - pos.y;
        hearsDecoy = (ndx * ndx + ndy * ndy) <= (noiseRadius * noiseRadius);
    }

    fsm_.update(dt, seesPlayer, hearsPlayer || hearsDecoy);

    if (seesPlayer || hearsPlayer) {
        lastKnownPlayer_ = playerCenter;
        hasInvestigateTarget_ = true;
        searchTimer_ = 2.5f;
    } else if (hearsDecoy) {
        lastKnownPlayer_ = noiseSource;
        hasInvestigateTarget_ = true;
        searchTimer_ = 3.0f;
    }

    repathTimer_ = std::max(0.0f, repathTimer_ - dt);

    if (fsm_.state() == AlertState::Idle) {
        hasInvestigateTarget_ = false;
        searchTimer_ = 0.0f;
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
                                                                       : 0.78f;
        followPath(dt, grid, speedScale);

        // If arrived at last known spot without seeing player, scan left/right before returning
        if (currentPath_.empty() && !seesPlayer && searchTimer_ > 0.0f) {
            searchTimer_ = std::max(0.0f, searchTimer_ - dt);
            facingRad_ = normalizeAngle(facingRad_ + std::sin(searchTimer_ * 4.0f) * 2.2f * dt);
        }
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
