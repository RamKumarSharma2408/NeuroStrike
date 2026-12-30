#pragma once

#include "ai/AlertFSM.hpp"
#include "ai/Pathfinder.hpp"
#include "world/collision.h"

#include <vector>

namespace neurostrike {

struct GuardSpawnDef {
    std::vector<Vec2> patrolTiles;
    float speed = 105.0f;
    float visionRange = 260.0f;
    float visionFovDeg = 70.0f;
};

/**
 * Autonomous stealth guard with A* patrol/investigation, raycast vision,
 * sound detection, and an AlertFSM.
 */
class Guard {
public:
    void init(const GuardSpawnDef& def, int tileSize);
    void update(float dt, const NS_TileGrid& grid, Vec2 playerCenter, float playerSoundRadius);

    Vec2 center() const { return Vec2{rect_.x + rect_.w * 0.5f, rect_.y + rect_.h * 0.5f}; }
    NS_RectF rect() const { return rect_; }
    float facingRad() const { return facingRad_; }
    float visionRange() const { return visionRange_; }
    float halfFovRad() const { return halfFovRad_; }

    AlertState alertState() const { return fsm_.state(); }
    float alertLevel() const { return fsm_.alertLevel(); }
    const std::vector<Vec2>& currentPath() const { return currentPath_; }

private:
    void followPath(float dt, const NS_TileGrid& grid, float speedScale);
    void rotateToward(float targetRad, float dt);

    NS_RectF rect_{0.0f, 0.0f, 28.0f, 28.0f};
    float facingRad_ = 0.0f;
    float baseSpeed_ = 105.0f;
    float visionRange_ = 260.0f;
    float halfFovRad_ = 0.610865f;  // 35 deg

    std::vector<Vec2> patrolWorld_;
    size_t patrolIndex_ = 0;

    std::vector<Vec2> currentPath_;
    Vec2 lastKnownPlayer_{0.0f, 0.0f};
    bool hasInvestigateTarget_ = false;
    float repathTimer_ = 0.0f;

    AlertFSM fsm_;
};

}  // namespace neurostrike
