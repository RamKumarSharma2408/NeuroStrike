#include "world/TileMap.hpp"
#include "world/collision.h"

#include "TestMacros.hpp"
#include <cmath>
#include <iostream>
#include <string>

namespace {

bool approxEqual(float a, float b, float eps = 0.01f) {
    return std::fabs(a - b) <= eps;
}

void testOpenSpaceMovement() {
    const int tiles[9] = {
        0, 0, 0,
        0, 0, 0,
        0, 0, 0
    };
    const NS_TileGrid grid{tiles, 3, 3, 32};
    const NS_RectF start{34.0f, 34.0f, 20.0f, 20.0f};

    const NS_RectF moved = ns_move_with_wall_slide(&grid, start, 6.0f, -4.0f);
    TEST_CHECK(approxEqual(moved.x, 40.0f));
    TEST_CHECK(approxEqual(moved.y, 30.0f));
}

void testWallBlockingAndSliding() {
    // 3x3 map with a solid wall in the right column (tx = 2)
    const int tiles[9] = {
        0, 0, 1,
        0, 0, 1,
        0, 0, 1
    };
    const NS_TileGrid grid{tiles, 3, 3, 32};
    // Player near the wall at x=42, width=20 -> right edge at 62, wall starts at 64.
    const NS_RectF start{42.0f, 32.0f, 20.0f, 20.0f};

    // Moving diagonally (+10 X into the wall, +12 Y along the corridor):
    // X should stop flush at 44 (64 - 20), while Y should still slide to 44.
    const NS_RectF moved = ns_move_with_wall_slide(&grid, start, 10.0f, 12.0f);
    TEST_CHECK(approxEqual(moved.x, 44.0f));
    TEST_CHECK(approxEqual(moved.y, 44.0f));
}

void testOutOfBoundsIsSolid() {
    const int tiles[4] = {
        0, 0,
        0, 0
    };
    const NS_TileGrid grid{tiles, 2, 2, 32};
    const NS_RectF start{2.0f, 2.0f, 20.0f, 20.0f};

    const NS_RectF moved = ns_move_with_wall_slide(&grid, start, -10.0f, -10.0f);
    TEST_CHECK(approxEqual(moved.x, 0.0f));
    TEST_CHECK(approxEqual(moved.y, 0.0f));
}

void testJsonTileMapLoad() {
    neurostrike::TileMap map;
    std::string error;
    const std::string levelPath = std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/levels/level1.json";
    const bool ok = map.loadFromFile(levelPath, error);
    TEST_CHECK(ok && error.empty());
    TEST_CHECK(map.width() == 36);
    TEST_CHECK(map.height() == 24);
    TEST_CHECK(map.tileSize() == 48);
    TEST_CHECK(map.guardSpawns().size() == 4);
    TEST_CHECK(!map.tutorialText().empty());
    TEST_CHECK(map.tileAt(map.extractionTileX(), map.extractionTileY()) == 0);
    // Border tile (0,0) is a wall, spawn tile should be walkable floor.
    TEST_CHECK(map.tileAt(0, 0) == 1);
    TEST_CHECK(map.tileAt(map.spawnTileX(), map.spawnTileY()) == 0);

    // Level 2: larger, harder guards & puzzles, valid extraction
    neurostrike::TileMap map2;
    std::string err2;
    const std::string level2Path = std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/levels/level2.json";
    TEST_CHECK(map2.loadFromFile(level2Path, err2) && err2.empty());
    TEST_CHECK(map2.width() == 40 && map2.height() == 26);
    TEST_CHECK(map2.guardSpawns().size() == 5);
    TEST_CHECK(map2.guardSpawns()[0].visionRange > map.guardSpawns()[0].visionRange);
    TEST_CHECK(map2.combatConfig().guardMaxHealth > map.combatConfig().guardMaxHealth);
    TEST_CHECK(map2.tileAt(map2.spawnTileX(), map2.spawnTileY()) == 0);
    TEST_CHECK(map2.tileAt(map2.extractionTileX(), map2.extractionTileY()) == 0);
}

}  // namespace

int main() {
    testOpenSpaceMovement();
    testWallBlockingAndSliding();
    testOutOfBoundsIsSolid();
    testJsonTileMapLoad();
    std::cout << "All Milestone 1 collision and TileMap tests passed!\n";
    return 0;
}
