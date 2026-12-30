#include "ai/Pathfinder.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace neurostrike {

namespace {

struct Node {
    int idx = 0;
    int f = 0;
    bool operator>(const Node& other) const { return f > other.f; }
};

int manhattan(int x1, int y1, int x2, int y2) {
    return std::abs(x1 - x2) + std::abs(y1 - y2);
}

}  // namespace

/*
 * Uses 4-directional A* with Manhattan distance heuristic on the tile grid.
 * Manhattan distance is admissible for 4-way movement and avoids diagonal corner
 * clipping against adjacent walls.
 */
std::vector<Vec2> Pathfinder::findPath(const NS_TileGrid& grid, Vec2 startWorld, Vec2 goalWorld) {
    if (grid.tiles == nullptr || grid.width <= 0 || grid.height <= 0 || grid.tile_size <= 0) {
        return {};
    }

    const float ts = static_cast<float>(grid.tile_size);
    const int sx = static_cast<int>(std::floor(startWorld.x / ts));
    const int sy = static_cast<int>(std::floor(startWorld.y / ts));
    const int gx = static_cast<int>(std::floor(goalWorld.x / ts));
    const int gy = static_cast<int>(std::floor(goalWorld.y / ts));

    if (ns_is_tile_solid(&grid, sx, sy) || ns_is_tile_solid(&grid, gx, gy)) {
        return {};
    }

    if (sx == gx && sy == gy) {
        return {Vec2{(static_cast<float>(gx) + 0.5f) * ts, (static_cast<float>(gy) + 0.5f) * ts}};
    }

    const int total = grid.width * grid.height;
    const int inf = std::numeric_limits<int>::max();
    std::vector<int> gScore(static_cast<size_t>(total), inf);
    std::vector<int> cameFrom(static_cast<size_t>(total), -1);
    std::vector<bool> closed(static_cast<size_t>(total), false);

    auto toIdx = [&](int x, int y) { return y * grid.width + x; };
    const int startIdx = toIdx(sx, sy);
    const int goalIdx = toIdx(gx, gy);

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    gScore[static_cast<size_t>(startIdx)] = 0;
    open.push(Node{startIdx, manhattan(sx, sy, gx, gy)});

    constexpr int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    while (!open.empty()) {
        const Node current = open.top();
        open.pop();

        if (current.idx == goalIdx) {
            std::vector<Vec2> path;
            for (int cur = goalIdx; cur != -1 && cur != startIdx; cur = cameFrom[static_cast<size_t>(cur)]) {
                const int cx = cur % grid.width;
                const int cy = cur / grid.width;
                path.push_back(Vec2{(static_cast<float>(cx) + 0.5f) * ts,
                                    (static_cast<float>(cy) + 0.5f) * ts});
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        if (closed[static_cast<size_t>(current.idx)]) {
            continue;
        }
        closed[static_cast<size_t>(current.idx)] = true;

        const int cx = current.idx % grid.width;
        const int cy = current.idx / grid.width;

        for (const auto& d : dirs) {
            const int nx = cx + d[0];
            const int ny = cy + d[1];
            if (ns_is_tile_solid(&grid, nx, ny)) {
                continue;
            }
            const int nIdx = toIdx(nx, ny);
            if (closed[static_cast<size_t>(nIdx)]) {
                continue;
            }

            const int tentativeG = gScore[static_cast<size_t>(current.idx)] + 1;
            if (tentativeG < gScore[static_cast<size_t>(nIdx)]) {
                cameFrom[static_cast<size_t>(nIdx)] = current.idx;
                gScore[static_cast<size_t>(nIdx)] = tentativeG;
                const int f = tentativeG + manhattan(nx, ny, gx, gy);
                open.push(Node{nIdx, f});
            }
        }
    }

    return {};
}

}  // namespace neurostrike
