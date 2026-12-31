#pragma once

#include "ai/Pathfinder.hpp"
#include "world/collision.h"

#include <string>
#include <vector>

namespace neurostrike {

enum class PropKind {
    Crate,
    Barrel,
    ExplosiveBarrel,
    Desk,
    Bed,
    Vehicle,
    Glass
};

struct PropDef {
    PropKind kind = PropKind::Crate;
    int tileX = 1;
    int tileY = 1;
};

struct LampDef {
    int tileX = 1;
    int tileY = 1;
    float radius = 140.0f;
    bool flicker = false;
};

struct WorldProp {
    PropKind kind = PropKind::Crate;
    NS_RectF rect{0.0f, 0.0f, 36.0f, 36.0f};
    int hp = 40;
    bool destructible = false;
    bool destroyed = false;
    bool blocksMovement = true;
};

}  // namespace neurostrike
