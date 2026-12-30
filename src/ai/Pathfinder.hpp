#pragma once

#include "world/collision.h"

#include <vector>

namespace neurostrike {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

/**
 * Computes a 4-directional A* path on the tile grid from startWorld to goalWorld.
 * Returns world-space tile centers (empty if no valid path exists).
 */
class Pathfinder {
public:
    static std::vector<Vec2> findPath(const NS_TileGrid& grid, Vec2 startWorld, Vec2 goalWorld);
};

}  // namespace neurostrike
