#pragma once

#include "ai/Guard.hpp"
#include "combat/CombatConfig.hpp"
#include "puzzle/Puzzle.hpp"
#include "world/PropSystem.hpp"
#include "world/collision.h"

#include <string>
#include <vector>

namespace neurostrike {

enum class InteractableKind {
    Door,
    Terminal,
    AlarmPanel
};

struct InteractableDef {
    std::string id;
    InteractableKind kind = InteractableKind::Terminal;
    int tileX = 1;
    int tileY = 1;
    MissionPuzzleType puzzleType = MissionPuzzleType::WireMatch;
    int difficulty = 1;
};

struct UpgradeStationDef {
    std::string id;
    std::string upgradeKey;  // "max_health", "ammo_capacity", "fire_rate"
    int tileX = 1;
    int tileY = 1;
    MissionPuzzleType puzzleType = MissionPuzzleType::Arithmetic;
    int difficulty = 1;
};

struct SecurityCameraDef {
    int tileX = 1;
    int tileY = 1;
    float baseAngleDeg = 0.0f;
    float sweepDeg = 70.0f;
    float sweepSpeed = 1.0f;
    float range = 260.0f;
    float fovDeg = 55.0f;
};

struct LaserGridDef {
    int tileX = 1;
    int tileY = 1;
    float period = 3.5f;
    float onDuration = 2.0f;
};

struct TreeDef {
    float tileX = 1.0f;
    float tileY = 1.0f;
    float scale = 1.85f;
    float rotDeg = 0.0f;
};

struct BushDef {
    float tileX = 1.0f;
    float tileY = 1.0f;
    float scale = 1.1f;
};

struct RockDef {
    float tileX = 1.0f;
    float tileY = 1.0f;
    int tileId = 237;
    float scale = 1.0f;
};

struct CollectibleDef {
    float tileX = 1.0f;
    float tileY = 1.0f;
    int value = 10;
    bool isGem = false;
};

struct MineDef {
    int tileX = 1;
    int tileY = 1;
};

struct SecretSpotDef {
    std::string secretId;
    std::string speaker;
    std::string message;
    int tileX = 1;
    int tileY = 1;
    bool isHeal = false;
};

/**
 * Loads and stores a 2D tile-based level, guard patrols, combat tuning, pickups, and interactables.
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
    int extractionTileX() const { return extractionTileX_; }
    int extractionTileY() const { return extractionTileY_; }
    const std::string& tutorialText() const { return tutorialText_; }
    const std::string& briefingText() const { return briefingText_; }
    const std::vector<GuardSpawnDef>& guardSpawns() const { return guardSpawns_; }
    const CombatConfig& combatConfig() const { return combatConfig_; }
    const std::vector<PickupDef>& pickupDefs() const { return pickupDefs_; }
    const std::vector<InteractableDef>& interactableDefs() const { return interactables_; }
    const std::vector<UpgradeStationDef>& upgradeStationDefs() const { return upgradeStations_; }
    const std::vector<SecurityCameraDef>& cameraDefs() const { return cameras_; }
    const std::vector<LaserGridDef>& laserDefs() const { return lasers_; }
    const std::vector<PropDef>& propDefs() const { return props_; }
    const std::vector<LampDef>& lampDefs() const { return lamps_; }
    const std::vector<TreeDef>& treeDefs() const { return trees_; }
    const std::vector<BushDef>& bushDefs() const { return bushes_; }
    const std::vector<RockDef>& rockDefs() const { return rocks_; }
    const std::vector<CollectibleDef>& collectibleDefs() const { return collectibles_; }
    const std::vector<MineDef>& mineDefs() const { return mines_; }
    const std::vector<SecretSpotDef>& secretSpotDefs() const { return secretSpots_; }
    bool isOutdoorRain() const { return outdoorRain_; }

    int tileAt(int tx, int ty) const;
    int groundTileAt(int tx, int ty) const;
    int wallTileAt(int tx, int ty) const;
    void setTileAt(int tx, int ty, int value);
    NS_TileGrid gridView() const;

private:
    std::string name_;
    int width_ = 0;
    int height_ = 0;
    int tileSize_ = 48;
    int spawnTileX_ = 1;
    int spawnTileY_ = 1;
    int extractionTileX_ = 1;
    int extractionTileY_ = 1;
    std::string tutorialText_;
    std::string briefingText_;
    std::vector<int> tiles_;
    std::vector<int> groundTiles_;
    std::vector<int> wallTiles_;
    std::vector<GuardSpawnDef> guardSpawns_;
    CombatConfig combatConfig_;
    std::vector<PickupDef> pickupDefs_;
    std::vector<InteractableDef> interactables_;
    std::vector<UpgradeStationDef> upgradeStations_;
    std::vector<SecurityCameraDef> cameras_;
    std::vector<LaserGridDef> lasers_;
    std::vector<PropDef> props_;
    std::vector<LampDef> lamps_;
    std::vector<TreeDef> trees_;
    std::vector<BushDef> bushes_;
    std::vector<RockDef> rocks_;
    std::vector<CollectibleDef> collectibles_;
    std::vector<MineDef> mines_;
    std::vector<SecretSpotDef> secretSpots_;
    bool outdoorRain_ = false;
};

}  // namespace neurostrike
