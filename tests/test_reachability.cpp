#include "TestMacros.hpp"
#include "world/TileMap.hpp"

#include <queue>
#include <string>
#include <utility>
#include <vector>

namespace {

void checkLevelReachability(int levelNum) {
    neurostrike::TileMap map;
    std::string err;
    const std::string path =
        std::string(NEUROSTRIKE_SOURCE_DATA_DIR) + "/levels/level" + std::to_string(levelNum) + ".json";
    TEST_CHECK(map.loadFromFile(path, err) && err.empty());

    const int w = map.width();
    const int h = map.height();
    const int sx = map.spawnTileX();
    const int sy = map.spawnTileY();
    TEST_CHECK(map.tileAt(sx, sy) != 1);

    // Locked doors are placed on walkable doorways and open once hacked
    std::vector<bool> isDoor(static_cast<size_t>(w * h), false);
    for (const auto& item : map.interactableDefs()) {
        if (item.kind == neurostrike::InteractableKind::Door &&
            item.tileX >= 0 && item.tileX < w && item.tileY >= 0 && item.tileY < h) {
            isDoor[static_cast<size_t>(item.tileY * w + item.tileX)] = true;
        }
    }

    std::vector<bool> visited(static_cast<size_t>(w * h), false);
    std::queue<std::pair<int, int>> q;
    q.push({sx, sy});
    visited[static_cast<size_t>(sy * w + sx)] = true;

    constexpr int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (!q.empty()) {
        const auto [cx, cy] = q.front();
        q.pop();
        for (const auto& d : dirs) {
            const int nx = cx + d[0];
            const int ny = cy + d[1];
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
            const size_t idx = static_cast<size_t>(ny * w + nx);
            if (visited[idx]) continue;
            if (map.tileAt(nx, ny) == 1 && !isDoor[idx]) continue;
            visited[idx] = true;
            q.push({nx, ny});
        }
    }

    // Verify every interactable, upgrade station, and extraction point is reachable
    for (const auto& item : map.interactableDefs()) {
        TEST_CHECK(visited[static_cast<size_t>(item.tileY * w + item.tileX)]);
    }
    for (const auto& st : map.upgradeStationDefs()) {
        TEST_CHECK(visited[static_cast<size_t>(st.tileY * w + st.tileX)]);
    }
    TEST_CHECK(visited[static_cast<size_t>(map.extractionTileY() * w + map.extractionTileX())]);
}

}  // namespace

int main() {
    for (int lvl = 1; lvl <= 5; ++lvl) {
        checkLevelReachability(lvl);
    }
    std::cout << "All 5 levels passed automated BFS reachability checks!\n";
    return 0;
}
