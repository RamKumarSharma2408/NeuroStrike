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

    groundTiles_.assign(static_cast<size_t>(width_) * static_cast<size_t>(height_), 7);
    if (root.contains("groundTiles") && root.at("groundTiles").is_array()) {
        const auto& gRows = root.at("groundTiles");
        for (int y = 0; y < std::min(height_, static_cast<int>(gRows.size())); ++y) {
            if (!gRows[y].is_array()) continue;
            for (int x = 0; x < std::min(width_, static_cast<int>(gRows[y].size())); ++x) {
                groundTiles_[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)] =
                    gRows[y][x].get<int>();
            }
        }
    }

    wallTiles_.assign(static_cast<size_t>(width_) * static_cast<size_t>(height_), 0);
    if (root.contains("wallTiles") && root.at("wallTiles").is_array()) {
        const auto& wRows = root.at("wallTiles");
        for (int y = 0; y < std::min(height_, static_cast<int>(wRows.size())); ++y) {
            if (!wRows[y].is_array()) continue;
            for (int x = 0; x < std::min(width_, static_cast<int>(wRows[y].size())); ++x) {
                wallTiles_[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)] =
                    wRows[y][x].get<int>();
            }
        }
    }

    if (root.contains("playerSpawn")) {
        const auto& spawn = root.at("playerSpawn");
        spawnTileX_ = spawn.value("x", 1);
        spawnTileY_ = spawn.value("y", 1);
    } else {
        spawnTileX_ = 1;
        spawnTileY_ = 1;
    }

    if (root.contains("extraction")) {
        const auto& ext = root.at("extraction");
        extractionTileX_ = ext.value("x", width_ - 2);
        extractionTileY_ = ext.value("y", height_ - 2);
    } else {
        extractionTileX_ = width_ - 2;
        extractionTileY_ = height_ - 2;
    }

    tutorialText_ = root.value("tutorialText", "");
    briefingText_ = root.value("briefing", "");
    outdoorRain_ = (root.value("weather", "dust") == "rain");

    guardSpawns_.clear();
    if (root.contains("guards") && root.at("guards").is_array()) {
        for (const auto& g : root.at("guards")) {
            GuardSpawnDef def;
            const std::string arch = g.value("archetype", "patrol");
            if (arch == "heavy") def.archetype = GuardArchetype::Heavy;
            else if (arch == "sniper") def.archetype = GuardArchetype::Sniper;
            else if (arch == "drone") def.archetype = GuardArchetype::Drone;
            else if (arch == "boss") def.archetype = GuardArchetype::Boss;
            else def.archetype = GuardArchetype::Patrol;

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

    combatConfig_ = CombatConfig{};
    if (root.contains("combat") && root.at("combat").is_object()) {
        const auto& c = root.at("combat");
        combatConfig_.playerMaxHealth = c.value("playerMaxHealth", combatConfig_.playerMaxHealth);
        combatConfig_.playerStartAmmo = c.value("playerStartAmmo", combatConfig_.playerStartAmmo);
        combatConfig_.playerMaxAmmo = c.value("playerMaxAmmo", combatConfig_.playerMaxAmmo);
        combatConfig_.playerBulletDamage = c.value("playerBulletDamage", combatConfig_.playerBulletDamage);
        combatConfig_.playerBulletSpeed = c.value("playerBulletSpeed", combatConfig_.playerBulletSpeed);
        combatConfig_.playerFireCooldown = c.value("playerFireCooldown", combatConfig_.playerFireCooldown);
        combatConfig_.guardMaxHealth = c.value("guardMaxHealth", combatConfig_.guardMaxHealth);
        combatConfig_.guardBulletDamage = c.value("guardBulletDamage", combatConfig_.guardBulletDamage);
        combatConfig_.guardBulletSpeed = c.value("guardBulletSpeed", combatConfig_.guardBulletSpeed);
        combatConfig_.guardFireCooldown = c.value("guardFireCooldown", combatConfig_.guardFireCooldown);
        combatConfig_.waveSize = c.value("waveSize", combatConfig_.waveSize);
        combatConfig_.waveInterval = c.value("waveInterval", combatConfig_.waveInterval);
        combatConfig_.maxWaves = c.value("maxWaves", combatConfig_.maxWaves);
        if (c.contains("waveSpawns") && c.at("waveSpawns").is_array()) {
            for (const auto& ws : c.at("waveSpawns")) {
                combatConfig_.waveSpawns.push_back(Vec2{ws.value("x", 1.0f), ws.value("y", 1.0f)});
            }
        }
    }

    pickupDefs_.clear();
    if (root.contains("pickups") && root.at("pickups").is_array()) {
        for (const auto& p : root.at("pickups")) {
            PickupDef def;
            const std::string typeStr = p.value("type", "ammo");
            def.type = (typeStr == "health") ? PickupType::Health : PickupType::Ammo;
            def.tileX = p.value("x", 1);
            def.tileY = p.value("y", 1);
            def.amount = p.value("amount", (def.type == PickupType::Health) ? 30 : 12);
            pickupDefs_.push_back(def);
        }
    }

    interactables_.clear();
    if (root.contains("interactables") && root.at("interactables").is_array()) {
        for (const auto& item : root.at("interactables")) {
            InteractableDef def;
            def.id = item.value("id", "obj");
            const std::string kindStr = item.value("kind", "terminal");
            if (kindStr == "door") {
                def.kind = InteractableKind::Door;
            } else if (kindStr == "alarm_panel") {
                def.kind = InteractableKind::AlarmPanel;
            } else {
                def.kind = InteractableKind::Terminal;
            }

            const std::string puzzleStr = item.value("puzzle", "wire_match");
            if (puzzleStr == "circuit_reroute") {
                def.puzzleType = MissionPuzzleType::CircuitReroute;
            } else if (puzzleStr == "pattern_sync") {
                def.puzzleType = MissionPuzzleType::PatternSync;
            } else if (puzzleStr == "keypad_memory") {
                def.puzzleType = MissionPuzzleType::KeypadMemory;
            } else if (puzzleStr == "frequency_tuning") {
                def.puzzleType = MissionPuzzleType::FrequencyTuning;
            } else if (puzzleStr == "bomb_defuse") {
                def.puzzleType = MissionPuzzleType::BombDefuse;
            } else {
                def.puzzleType = MissionPuzzleType::WireMatch;
            }

            def.tileX = item.value("x", 1);
            def.tileY = item.value("y", 1);
            def.difficulty = item.value("difficulty", 1);
            interactables_.push_back(std::move(def));
        }
    }

    upgradeStations_.clear();
    if (root.contains("upgradeStations") && root.at("upgradeStations").is_array()) {
        for (const auto& st : root.at("upgradeStations")) {
            UpgradeStationDef def;
            def.id = st.value("id", "upg");
            def.upgradeKey = st.value("upgrade", "max_health");
            def.tileX = st.value("x", 1);
            def.tileY = st.value("y", 1);
            def.difficulty = st.value("difficulty", 1);
            const std::string puzzleStr = st.value("puzzle", "arithmetic");
            if (puzzleStr == "cipher") {
                def.puzzleType = MissionPuzzleType::Cipher;
            } else if (puzzleStr == "logic_grid") {
                def.puzzleType = MissionPuzzleType::LogicGrid;
            } else {
                def.puzzleType = MissionPuzzleType::Arithmetic;
            }
            upgradeStations_.push_back(std::move(def));
        }
    }

    cameras_.clear();
    if (root.contains("cameras") && root.at("cameras").is_array()) {
        for (const auto& cam : root.at("cameras")) {
            SecurityCameraDef def;
            def.tileX = cam.value("x", 1);
            def.tileY = cam.value("y", 1);
            def.baseAngleDeg = cam.value("angle", 0.0f);
            def.sweepDeg = cam.value("sweep", 70.0f);
            def.sweepSpeed = cam.value("speed", 1.0f);
            def.range = cam.value("range", 260.0f);
            def.fovDeg = cam.value("fov", 55.0f);
            cameras_.push_back(def);
        }
    }

    lasers_.clear();
    if (root.contains("lasers") && root.at("lasers").is_array()) {
        for (const auto& l : root.at("lasers")) {
            LaserGridDef def;
            def.tileX = l.value("x", 1);
            def.tileY = l.value("y", 1);
            def.period = l.value("period", 3.5f);
            def.onDuration = l.value("onDuration", 2.0f);
            lasers_.push_back(def);
        }
    }

    props_.clear();
    if (root.contains("props") && root.at("props").is_array()) {
        for (const auto& p : root.at("props")) {
            PropDef def;
            const std::string k = p.value("kind", "crate");
            if (k == "barrel") def.kind = PropKind::Barrel;
            else if (k == "explosive_barrel") def.kind = PropKind::ExplosiveBarrel;
            else if (k == "desk") def.kind = PropKind::Desk;
            else if (k == "bed") def.kind = PropKind::Bed;
            else if (k == "vehicle") def.kind = PropKind::Vehicle;
            else if (k == "glass") def.kind = PropKind::Glass;
            else def.kind = PropKind::Crate;
            def.tileX = p.value("x", 1);
            def.tileY = p.value("y", 1);
            props_.push_back(def);
        }
    }

    lamps_.clear();
    if (root.contains("lamps") && root.at("lamps").is_array()) {
        for (const auto& l : root.at("lamps")) {
            LampDef def;
            def.tileX = l.value("x", 1);
            def.tileY = l.value("y", 1);
            def.radius = l.value("radius", 145.0f);
            def.flicker = l.value("flicker", false);
            lamps_.push_back(def);
        }
    }

    trees_.clear();
    if (root.contains("trees") && root.at("trees").is_array()) {
        for (const auto& t : root.at("trees")) {
            TreeDef def;
            def.tileX = t.value("x", 1.0f);
            def.tileY = t.value("y", 1.0f);
            def.scale = t.value("scale", 1.85f);
            def.rotDeg = t.value("rot", 0.0f);
            trees_.push_back(def);
        }
    }

    bushes_.clear();
    if (root.contains("bushes") && root.at("bushes").is_array()) {
        for (const auto& b : root.at("bushes")) {
            BushDef def;
            def.tileX = b.value("x", 1.0f);
            def.tileY = b.value("y", 1.0f);
            def.scale = b.value("scale", 1.1f);
            bushes_.push_back(def);
        }
    }

    rocks_.clear();
    if (root.contains("rocks") && root.at("rocks").is_array()) {
        for (const auto& r : root.at("rocks")) {
            RockDef def;
            def.tileX = r.value("x", 1.0f);
            def.tileY = r.value("y", 1.0f);
            def.tileId = r.value("tile", 237);
            def.scale = r.value("scale", 1.0f);
            rocks_.push_back(def);
        }
    }

    collectibles_.clear();
    if (root.contains("collectibles") && root.at("collectibles").is_array()) {
        for (const auto& c : root.at("collectibles")) {
            CollectibleDef def;
            def.tileX = c.value("x", 1.0f);
            def.tileY = c.value("y", 1.0f);
            def.value = c.value("value", 10);
            def.isGem = c.value("gem", false);
            collectibles_.push_back(def);
        }
    }

    mines_.clear();
    if (root.contains("mines") && root.at("mines").is_array()) {
        for (const auto& m : root.at("mines")) {
            MineDef def;
            def.tileX = m.value("x", 1);
            def.tileY = m.value("y", 1);
            mines_.push_back(def);
        }
    }

    secretSpots_.clear();
    if (root.contains("secrets") && root.at("secrets").is_array()) {
        for (const auto& s : root.at("secrets")) {
            SecretSpotDef def;
            def.secretId = s.value("id", "");
            def.speaker = s.value("speaker", "SECRET");
            def.message = s.value("message", "");
            def.tileX = s.value("x", 1);
            def.tileY = s.value("y", 1);
            def.isHeal = s.value("heal", false);
            if (!def.secretId.empty()) {
                secretSpots_.push_back(std::move(def));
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

int TileMap::groundTileAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_ || groundTiles_.empty()) {
        return 7;
    }
    return groundTiles_[static_cast<size_t>(ty) * static_cast<size_t>(width_) + static_cast<size_t>(tx)];
}

int TileMap::wallTileAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_ || wallTiles_.empty()) {
        return 0;
    }
    return wallTiles_[static_cast<size_t>(ty) * static_cast<size_t>(width_) + static_cast<size_t>(tx)];
}

void TileMap::setTileAt(int tx, int ty, int value) {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) {
        return;
    }
    tiles_[static_cast<size_t>(ty) * static_cast<size_t>(width_) + static_cast<size_t>(tx)] = value;
}

NS_TileGrid TileMap::gridView() const {
    return NS_TileGrid{tiles_.data(), width_, height_, tileSize_};
}

}  // namespace neurostrike
