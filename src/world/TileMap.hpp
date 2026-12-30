#pragma once

#include "ai/Guard.hpp"
#include "combat/CombatConfig.hpp"
#include "world/collision.h"

#include <string>
#include <vector>

namespace neurostrike {

/**
 * Loads and stores a 2D tile-based level, guard patrols, combat tuning, and pickups from JSON.
 */
class TileMap {
public:
    bool loadFromFile(const std::string& path, std::string& outError);

    const std::string& name() const { return name_; }
    int width() const { return width_; }
    int height() const { return height_; }
    int tileSize() const { return tileSize_; }
    int spawnTileX() const { return spawnTileX_; }
    int spawnTileY() const { return spawnTileY_; }
    const std::vector<GuardSpawnDef>& guardSpawns() const { return guardSpawns_; }
    const CombatConfig& combatConfig() const { return combatConfig_; }
    const std::vector<PickupDef>& pickupDefs() const { return pickupDefs_; }

    int tileAt(int tx, int ty) const;
    NS_TileGrid gridView() const;

private:
    std::string name_;
    int width_ = 0;
    int height_ = 0;
    int tileSize_ = 48;
    int spawnTileX_ = 1;
    int spawnTileY_ = 1;
    std::vector<int> tiles_;
    std::vector<GuardSpawnDef> guardSpawns_;
    CombatConfig combatConfig_;
    std::vector<PickupDef> pickupDefs_;
};

}  // namespace neurostrike
