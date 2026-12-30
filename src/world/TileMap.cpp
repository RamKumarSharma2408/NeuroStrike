#include "world/TileMap.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace neurostrike {

bool TileMap::loadFromFile(const std::string& path, std::string& outError) {
    std::ifstream file(path);
    if (!file.is_open()) {
        outError = "Could not open level file: " + path;
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const nlohmann::json::parse_error& err) {
        outError = std::string("JSON parse error: ") + err.what();
        return false;
    }

    if (!root.contains("width") || !root.contains("height") ||
        !root.contains("tileSize") || !root.contains("tiles")) {
        outError = "Level JSON missing required fields (width, height, tileSize, tiles).";
        return false;
    }

    const int width = root.at("width").get<int>();
    const int height = root.at("height").get<int>();
    const int tileSize = root.at("tileSize").get<int>();
    if (width <= 0 || height <= 0 || tileSize <= 0) {
        outError = "Level dimensions and tileSize must be positive.";
        return false;
    }

    const auto& rows = root.at("tiles");
    if (!rows.is_array() || static_cast<int>(rows.size()) != height) {
        outError = "Level 'tiles' array height does not match 'height'.";
        return false;
    }

    std::vector<int> parsedTiles;
    parsedTiles.reserve(static_cast<size_t>(width) * static_cast<size_t>(height));

    for (const auto& row : rows) {
        if (!row.is_array() || static_cast<int>(row.size()) != width) {
            outError = "Level 'tiles' row width does not match 'width'.";
            return false;
        }
        for (const auto& cell : row) {
            parsedTiles.push_back(cell.get<int>());
        }
    }

    name_ = root.value("name", "Unnamed Level");
    width_ = width;
    height_ = height;
    tileSize_ = tileSize;
    tiles_ = std::move(parsedTiles);

    if (root.contains("playerSpawn")) {
        const auto& spawn = root.at("playerSpawn");
        spawnTileX_ = spawn.value("x", 1);
        spawnTileY_ = spawn.value("y", 1);
    } else {
        spawnTileX_ = 1;
        spawnTileY_ = 1;
    }

    guardSpawns_.clear();
    if (root.contains("guards") && root.at("guards").is_array()) {
        for (const auto& g : root.at("guards")) {
            GuardSpawnDef def;
            def.speed = g.value("speed", 105.0f);
            def.visionRange = g.value("visionRange", 260.0f);
            def.visionFovDeg = g.value("visionFovDeg", 70.0f);
            if (g.contains("patrol") && g.at("patrol").is_array()) {
                for (const auto& wp : g.at("patrol")) {
                    def.patrolTiles.push_back(Vec2{wp.value("x", 1.0f), wp.value("y", 1.0f)});
                }
            }
            if (!def.patrolTiles.empty()) {
                guardSpawns_.push_back(std::move(def));
            }
        }
    }

    return true;
}

int TileMap::tileAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) {
        return 1;
    }
    return tiles_[static_cast<size_t>(ty) * static_cast<size_t>(width_) + static_cast<size_t>(tx)];
}

NS_TileGrid TileMap::gridView() const {
    return NS_TileGrid{tiles_.data(), width_, height_, tileSize_};
}

}  // namespace neurostrike
