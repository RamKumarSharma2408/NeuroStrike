#include "combat/CombatSystem.hpp"
#include "ai/los.h"

#include <algorithm>
#include <cmath>

namespace neurostrike {

namespace {

bool rectsOverlap(NS_RectF a, NS_RectF b) {
    return a.x < b.x + b.w && a.x + a.w > b.x &&
           a.y < b.y + b.h && a.y + a.h > b.y;
}

bool pointInRect(Vec2 p, NS_RectF r) {
    return p.x >= r.x && p.x <= r.x + r.w &&
           p.y >= r.y && p.y <= r.y + r.h;
}

}  // namespace

void PlayerCombatStats::takeDamage(int amount) {
    if (amount <= 0) {
        return;
    }
    health = std::max(0, health - amount);
    hitFlashTimer = 0.14f;
}

void PlayerCombatStats::heal(int amount) {
    if (amount <= 0) {
        return;
    }
    health = std::min(maxHealth, health + amount);
}

void PlayerCombatStats::addAmmo(int amount) {
    if (amount <= 0) {
        return;
    }
    ammo = std::min(maxAmmo, ammo + amount);
}

void CombatSystem::init(const CombatConfig& config, const std::vector<PickupDef>& pickups, int tileSize) {
    config_ = config;
    tileSize_ = std::max(1, tileSize);

    player_ = PlayerCombatStats{};
    player_.maxHealth = std::max(1, config_.playerMaxHealth);
    player_.health = player_.maxHealth;
    player_.maxAmmo = std::max(0, config_.playerMaxAmmo);
    player_.ammo = std::clamp(config_.playerStartAmmo, 0, player_.maxAmmo);

    projectiles_.clear();
    pickups_.clear();
    const float ts = static_cast<float>(tileSize_);
    const float size = ts * 0.42f;
    for (const auto& def : pickups) {
        Pickup p;
        p.type = def.type;
        p.amount = def.amount;
        p.rect = NS_RectF{
            static_cast<float>(def.tileX) * ts + (ts - size) * 0.5f,
            static_cast<float>(def.tileY) * ts + (ts - size) * 0.5f,
            size,
            size
        };
        p.active = true;
        pickups_.push_back(p);
    }

    waveTimer_ = config_.waveInterval;
    wavesSpawned_ = 0;
    appliedUpgrades_.clear();
}

void CombatSystem::applyUpgrade(const std::string& upgradeKey) {
    if (appliedUpgrades_.find(upgradeKey) != appliedUpgrades_.end()) {
        return;
    }
    appliedUpgrades_.insert(upgradeKey);

    if (upgradeKey == "max_health") {
        player_.maxHealth += 30;
        player_.health = std::min(player_.maxHealth, player_.health + 30);
    } else if (upgradeKey == "ammo_capacity") {
        player_.maxAmmo += 12;
        player_.ammo = std::min(player_.maxAmmo, player_.ammo + 12);
    } else if (upgradeKey == "fire_rate") {
        config_.playerFireCooldown = std::max(0.08f, config_.playerFireCooldown * 0.75f);
    }
}

bool CombatSystem::tryPlayerFire(Vec2 origin, Vec2 aimDir) {
    if (!player_.isAlive() || player_.fireCooldown > 0.0f || player_.ammo <= 0) {
        return false;
    }

    const float len = std::sqrt(aimDir.x * aimDir.x + aimDir.y * aimDir.y);
    Vec2 dir = (len > 1e-4f) ? Vec2{aimDir.x / len, aimDir.y / len} : Vec2{1.0f, 0.0f};

    Projectile proj;
    proj.pos = Vec2{origin.x + dir.x * 16.0f, origin.y + dir.y * 16.0f};
    proj.vel = Vec2{dir.x * config_.playerBulletSpeed, dir.y * config_.playerBulletSpeed};
    proj.damage = config_.playerBulletDamage;
    proj.fromPlayer = true;
    proj.active = true;
    projectiles_.push_back(proj);

    --player_.ammo;
    player_.fireCooldown = config_.playerFireCooldown;
    player_.muzzleFlashTimer = 0.06f;
    player_.muzzleDir = dir;
    return true;
}

CombatStepEvents CombatSystem::update(float dt,
                                      const NS_TileGrid& grid,
                                      const NS_RectF& playerRect,
                                      Vec2 playerCenter,
                                      std::vector<Guard>& guards,
                                      bool inCombat) {
    CombatStepEvents events;

    player_.fireCooldown = std::max(0.0f, player_.fireCooldown - dt);
    player_.hitFlashTimer = std::max(0.0f, player_.hitFlashTimer - dt);
    player_.muzzleFlashTimer = std::max(0.0f, player_.muzzleFlashTimer - dt);

    // Guards in Combat state with unobstructed LOS shoot back
    if (player_.isAlive()) {
        for (auto& guard : guards) {
            if (!guard.isAlive() || guard.alertState() != AlertState::Combat) {
                continue;
            }
            const Vec2 gc = guard.center();
            if (guard.canFire() && ns_has_line_of_sight(&grid, gc.x, gc.y, playerCenter.x, playerCenter.y) != 0) {
                const float dx = playerCenter.x - gc.x;
                const float dy = playerCenter.y - gc.y;
                const float len = std::sqrt(dx * dx + dy * dy);
                if (len > 1e-4f) {
                    Projectile shot;
                    shot.pos = Vec2{gc.x + (dx / len) * 16.0f, gc.y + (dy / len) * 16.0f};
                    shot.vel = Vec2{(dx / len) * config_.guardBulletSpeed, (dy / len) * config_.guardBulletSpeed};
                    shot.damage = config_.guardBulletDamage;
                    shot.fromPlayer = false;
                    shot.active = true;
                    projectiles_.push_back(shot);
                    guard.resetFireCooldown(config_.guardFireCooldown);
                }
            }
        }
    }

    // Move projectiles and resolve wall/entity collisions
    const float ts = static_cast<float>(grid.tile_size);
    for (auto& proj : projectiles_) {
        if (!proj.active) {
            continue;
        }
        proj.pos.x += proj.vel.x * dt;
        proj.pos.y += proj.vel.y * dt;

        const int tx = static_cast<int>(std::floor(proj.pos.x / ts));
        const int ty = static_cast<int>(std::floor(proj.pos.y / ts));
        if (ns_is_tile_solid(&grid, tx, ty) != 0) {
            proj.active = false;
            continue;
        }

        if (proj.fromPlayer) {
            for (auto& guard : guards) {
                if (guard.isAlive() && pointInRect(proj.pos, guard.rect())) {
                    guard.takeDamage(proj.damage);
                    guard.forceCombat(playerCenter);
                    proj.active = false;
                    events.guardHit = true;
                    if (!guard.isAlive()) {
                        events.guardKilled = true;
                    }
                    break;
                }
            }
        } else if (player_.isAlive() && pointInRect(proj.pos, playerRect)) {
            player_.takeDamage(proj.damage);
            proj.active = false;
            events.playerHit = true;
        }
    }

    projectiles_.erase(
        std::remove_if(projectiles_.begin(), projectiles_.end(),
                       [](const Projectile& p) { return !p.active; }),
        projectiles_.end());

    // Remove defeated guards
    guards.erase(
        std::remove_if(guards.begin(), guards.end(),
                       [](const Guard& g) { return !g.isAlive(); }),
        guards.end());

    // Collect pickups
    if (player_.isAlive()) {
        for (auto& p : pickups_) {
            if (!p.active || !rectsOverlap(playerRect, p.rect)) {
                continue;
            }
            if (p.type == PickupType::Health && player_.health < player_.maxHealth) {
                player_.heal(p.amount);
                p.active = false;
                events.pickupCollected = true;
            } else if (p.type == PickupType::Ammo && player_.ammo < player_.maxAmmo) {
                player_.addAmmo(p.amount);
                p.active = false;
                events.pickupCollected = true;
            }
        }
    }

    // Spawn small reinforcement waves while in Combat
    if (inCombat && player_.isAlive() && wavesSpawned_ < config_.maxWaves && !config_.waveSpawns.empty()) {
        waveTimer_ -= dt;
        if (waveTimer_ <= 0.0f) {
            spawnWave(playerCenter, guards);
            waveTimer_ = config_.waveInterval;
            events.waveSpawned = true;
        }
    } else if (!inCombat) {
        waveTimer_ = config_.waveInterval;
    }

    return events;
}

void CombatSystem::spawnWave(Vec2 playerCenter, std::vector<Guard>& guards) {
    for (int i = 0; i < config_.waveSize; ++i) {
        const Vec2 spawnTile = config_.waveSpawns[static_cast<size_t>(i) % config_.waveSpawns.size()];
        GuardSpawnDef def;
        def.patrolTiles = {spawnTile};
        def.speed = 118.0f;
        def.visionRange = 280.0f;
        def.visionFovDeg = 75.0f;

        Guard reinforcement;
        reinforcement.init(def, tileSize_, config_.guardMaxHealth);
        reinforcement.forceCombat(playerCenter);
        guards.push_back(std::move(reinforcement));
    }
    ++wavesSpawned_;
}

}  // namespace neurostrike
