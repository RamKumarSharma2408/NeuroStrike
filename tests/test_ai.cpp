#include "ai/AlertFSM.hpp"
#include "ai/Pathfinder.hpp"
#include "ai/los.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

namespace {

void testLineOfSightAndVisionCone() {
    // 5x5 grid with a wall pillar at (2, 2)
    const int tiles[25] = {
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 1, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0
    };
    const NS_TileGrid grid{tiles, 5, 5, 32};

    // Unobstructed horizontal sight along row 1
    assert(ns_has_line_of_sight(&grid, 16.0f, 48.0f, 144.0f, 48.0f) == 1);

    // Blocked across row 2 by pillar at (2, 2)
    assert(ns_has_line_of_sight(&grid, 16.0f, 80.0f, 144.0f, 80.0f) == 0);

    // Vision cone facing right (0 rad), 90 deg total FOV (half = pi/4)
    constexpr float kHalfFov = 0.785398f;
    // Target in front and clear
    assert(ns_is_in_vision_cone(&grid, 16.0f, 48.0f, 0.0f, kHalfFov, 200.0f, 112.0f, 48.0f) == 1);
    // Target behind guard
    assert(ns_is_in_vision_cone(&grid, 80.0f, 48.0f, 0.0f, kHalfFov, 200.0f, 16.0f, 48.0f) == 0);
    // Target in front but blocked by pillar
    assert(ns_is_in_vision_cone(&grid, 16.0f, 80.0f, 0.0f, kHalfFov, 200.0f, 144.0f, 80.0f) == 0);
    // Target out of range
    assert(ns_is_in_vision_cone(&grid, 16.0f, 48.0f, 0.0f, kHalfFov, 50.0f, 144.0f, 48.0f) == 0);
}

void testAStarPathfinding() {
    // 5x5 grid with a wall barrier across x=2 except at y=4
    const int tiles[25] = {
        0, 0, 1, 0, 0,
        0, 0, 1, 0, 0,
        0, 0, 1, 0, 0,
        0, 0, 1, 0, 0,
        0, 0, 0, 0, 0
    };
    const NS_TileGrid grid{tiles, 5, 5, 32};

    const std::vector<neurostrike::Vec2> path =
        neurostrike::Pathfinder::findPath(grid, {16.0f, 16.0f}, {144.0f, 16.0f});
    assert(!path.empty());

    // Final waypoint must be center of goal tile (4, 0) -> (144, 16)
    assert(std::fabs(path.back().x - 144.0f) < 0.5f);
    assert(std::fabs(path.back().y - 16.0f) < 0.5f);

    // Every step in path must be on a walkable tile
    for (const auto& pt : path) {
        const int tx = static_cast<int>(std::floor(pt.x / 32.0f));
        const int ty = static_cast<int>(std::floor(pt.y / 32.0f));
        assert(ns_is_tile_solid(&grid, tx, ty) == 0);
    }

    // Goal inside solid wall -> empty path
    const std::vector<neurostrike::Vec2> blocked =
        neurostrike::Pathfinder::findPath(grid, {16.0f, 16.0f}, {80.0f, 16.0f});
    assert(blocked.empty());
}

void testAlertFsmEscalationAndDecay() {
    neurostrike::AlertFSM fsm;
    assert(fsm.state() == neurostrike::AlertState::Idle);

    // Seeing player for 0.5s -> Suspicious
    for (int i = 0; i < 5; ++i) {
        fsm.update(0.1f, true, false);
    }
    assert(fsm.state() == neurostrike::AlertState::Suspicious);

    // Continuing > 1.5s total -> Combat
    for (int i = 0; i < 12; ++i) {
        fsm.update(0.1f, true, false);
    }
    assert(fsm.state() == neurostrike::AlertState::Combat);

    // Evading for several seconds -> decays back to Idle
    for (int i = 0; i < 80; ++i) {
        fsm.update(0.1f, false, false);
    }
    assert(fsm.state() == neurostrike::AlertState::Idle);

    // Sound alone raises alert to Suspicious/Alert, not Combat
    for (int i = 0; i < 30; ++i) {
        fsm.update(0.1f, false, true);
    }
    assert(fsm.state() == neurostrike::AlertState::Alert);
}

}  // namespace

int main() {
    testLineOfSightAndVisionCone();
    testAStarPathfinding();
    testAlertFsmEscalationAndDecay();
    std::cout << "All Milestone 2 AI (LOS, A*, AlertFSM) tests passed!\n";
    return 0;
}
