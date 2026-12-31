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
    decoys_.clear();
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

float CombatSystem::currentWeaponNoiseRadius() const {
    switch (player_.weapon) {
        case WeaponType::SilencedPistol: return 95.0f;
        case WeaponType::Rifle:          return 340.0f;
        case WeaponType::Shotgun:        return 420.0f;
    }
    return 300.0f;
}

bool CombatSystem::tryPlayerFire(Vec2 origin, Vec2 aimDir) {
    if (!player_.isAlive() || player_.fireCooldown > 0.0f || player_.ammo <= 0) {
        return false;
    }

    const float len = std::sqrt(aimDir.x * aimDir.x + aimDir.y * aimDir.y);
    Vec2 dir = (len > 1e-4f) ? Vec2{aimDir.x / len, aimDir.y / len} : Vec2{1.0f, 0.0f};
    const float baseAngle = std::atan2(dir.y, dir.x);

    int pellets = 1;
    float spreadRad = 0.0f;
    float speed = config_.playerBulletSpeed;
    int damage = config_.playerBulletDamage;
    float cooldown = config_.playerFireCooldown;

    if (player_.weapon == WeaponType::Rifle) {
        damage = std::max(12, static_cast<int>(config_.playerBulletDamage * 0.72f));
        speed = config_.playerBulletSpeed * 1.15f;
        cooldown = std::max(0.08f, config_.playerFireCooldown * 0.58f);
    } else if (player_.weapon == WeaponType::Shotgun) {
        pellets = 5;
        spreadRad = 0.24f;  // ~14 degrees total half-spread
        damage = std::max(10, static_cast<int>(config_.playerBulletDamage * 0.52f));
        speed = config_.playerBulletSpeed * 0.88f;
        cooldown = config_.playerFireCooldown * 2.4f;
    }

    for (int i = 0; i < pellets; ++i) {
        float offset = 0.0f;
        if (pellets > 1) {
            offset = -spreadRad + (2.0f * spreadRad) * (static_cast<float>(i) / static_cast<float>(pellets - 1));
        }
        const float ang = baseAngle + offset;
        const Vec2 pDir{std::cos(ang), std::sin(ang)};

        Projectile proj;
        proj.pos = Vec2{origin.x + pDir.x * 16.0f, origin.y + pDir.y * 16.0f};
        proj.vel = Vec2{pDir.x * speed, pDir.y * speed};
        proj.damage = damage;
        proj.fromPlayer = true;
        proj.active = true;
        projectiles_.push_back(proj);
    }

    --player_.ammo;
    player_.fireCooldown = cooldown;
    player_.muzzleFlashTimer = 0.06f;
    player_.muzzleDir = dir;
    return true;
}

bool CombatSystem::tryThrowDecoy(Vec2 origin, Vec2 aimDir) {
    if (!player_.isAlive() || player_.decoyCooldown > 0.0f) {
        return false;
    }
    const float len = std::sqrt(aimDir.x * aimDir.x + aimDir.y * aimDir.y);
    Vec2 dir = (len > 1e-4f) ? Vec2{aimDir.x / len, aimDir.y / len} : Vec2{1.0f, 0.0f};

    Decoy d;
    d.pos = Vec2{origin.x + dir.x * 14.0f, origin.y + dir.y * 14.0f};
    d.vel = Vec2{dir.x * 340.0f, dir.y * 340.0f};
    d.travelLeft = 220.0f;
    d.pulseTimer = 0.35f;
    d.landed = false;
    d.active = true;
    decoys_.push_back(d);

    player_.decoyCooldown = 2.0f;
    return true;
}

CombatStepEvents CombatSystem::update(float dt,
                                      const NS_TileGrid& grid,
                                      const NS_RectF& playerRect,
                                      Vec2 playerCenter,
                                      std::vector<Guard>& guards,
                                      bool inCombat,
                                      std::vector<WorldProp>* props) {
    CombatStepEvents events;

    player_.fireCooldown = std::max(0.0f, player_.fireCooldown - dt);
    player_.decoyCooldown = std::max(0.0f, player_.decoyCooldown - dt);
    player_.hitFlashTimer = std::max(0.0f, player_.hitFlashTimer - dt);
    player_.muzzleFlashTimer = std::max(0.0f, player_.muzzleFlashTimer - dt);

    const float ts = static_cast<float>(grid.tile_size);

    // Update decoys
    for (auto& d : decoys_) {
        if (!d.active) continue;
        if (!d.landed) {
            const float stepX = d.vel.x * dt;
            const float stepY = d.vel.y * dt;
            const float nx = d.pos.x + stepX;
            const float ny = d.pos.y + stepY;
            const int tx = static_cast<int>(std::floor(nx / ts));
            const int ty = static_cast<int>(std::floor(ny / ts));
            if (ns_is_tile_solid(&grid, tx, ty) != 0) {
                d.landed = true;
                events.decoyLanded = true;
            } else {
                d.pos.x = nx;
                d.pos.y = ny;
                d.travelLeft -= std::sqrt(stepX * stepX + stepY * stepY);
                if (d.travelLeft <= 0.0f) {
                    d.landed = true;
                    events.decoyLanded = true;
                }
            }
        } else {
            d.pulseTimer -= dt;
            events.decoyNoisePos = d.pos;
            events.decoyNoiseRadius = 290.0f;
            if (d.pulseTimer <= 0.0f) {
                d.active = false;
            }
        }
    }
    decoys_.erase(
        std::remove_if(decoys_.begin(), decoys_.end(), [](const Decoy& d) { return !d.active; }),
        decoys_.end());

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
                    const float bulletSpd = (guard.archetype() == GuardArchetype::Sniper)
                                                ? config_.guardBulletSpeed * 1.45f
                                                : config_.guardBulletSpeed;
                    const int dmg = (guard.archetype() == GuardArchetype::Sniper)
                                        ? config_.guardBulletDamage + 12
                                        : config_.guardBulletDamage;
                    const float cd = (guard.archetype() == GuardArchetype::Drone)
                                         ? config_.guardFireCooldown * 0.7f
                                         : (guard.archetype() == GuardArchetype::Sniper)
                                               ? config_.guardFireCooldown * 1.45f
                                               : config_.guardFireCooldown;
                    Projectile shot;
                    shot.pos = Vec2{gc.x + (dx / len) * 16.0f, gc.y + (dy / len) * 16.0f};
                    shot.vel = Vec2{(dx / len) * bulletSpd, (dy / len) * bulletSpd};
                    shot.damage = dmg;
                    shot.fromPlayer = false;
                    shot.active = true;
                    projectiles_.push_back(shot);
                    guard.resetFireCooldown(cd);
                }
            }
        }
    }

    // Move projectiles and resolve wall/entity collisions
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

        // Check prop collisions (cover, destructible crates, explosive barrels, glass)
        if (props != nullptr) {
            bool hitProp = false;
            for (auto& prop : *props) {
                if (prop.destroyed) continue;
                if (pointInRect(proj.pos, prop.rect)) {
                    proj.active = false;
                    hitProp = true;
                    if (prop.destructible) {
                        prop.hp -= proj.damage;
                        if (prop.hp <= 0) {
                            prop.destroyed = true;
                            const Vec2 pCenter{prop.rect.x + prop.rect.w * 0.5f,
                                               prop.rect.y + prop.rect.h * 0.5f};
                            if (prop.kind == PropKind::ExplosiveBarrel) {
                                events.explosionTriggered = true;
                                events.explosionPos = pCenter;
                                constexpr float kRadSq = 125.0f * 125.0f;
                                for (auto& g : guards) {
                                    const Vec2 gc = g.center();
                                    const float edx = gc.x - pCenter.x;
                                    const float edy = gc.y - pCenter.y;
                                    if (edx * edx + edy * edy <= kRadSq) {
                                        g.setShielded(false);
                                        g.takeDamage(90);
                                        g.forceCombat(playerCenter);
                                    }
                                }
                            } else if (prop.kind == PropKind::Glass) {
                                events.glassBroken = true;
                                events.glassPos = pCenter;
                            }
                        }
                    }
                    break;
                }
            }
            if (hitProp) continue;
        }

        if (proj.fromPlayer) {
            for (auto& guard : guards) {
                if (guard.isAlive() && pointInRect(proj.pos, guard.rect())) {
                    guard.takeDamage(proj.damage);
                    const float vLen = std::sqrt(proj.vel.x * proj.vel.x + proj.vel.y * proj.vel.y);
                    if (vLen > 1e-4f) {
                        guard.applyKnockback((proj.vel.x / vLen) * 8.0f, (proj.vel.y / vLen) * 8.0f, grid);
                    }
                    guard.forceCombat(playerCenter);
                    proj.active = false;
                    events.guardHit = true;
                    events.lastHitPos = proj.pos;
                    if (!guard.isAlive()) {
                        events.guardKilled = true;
                    }
                    break;
                }
            }
        } else if (player_.isAlive() && pointInRect(proj.pos, playerRect)) {
            player_.takeDamage(proj.damage);
            const float vLen = std::sqrt(proj.vel.x * proj.vel.x + proj.vel.y * proj.vel.y);
            if (vLen > 1e-4f) {
                events.lastPlayerKnockback = Vec2{(proj.vel.x / vLen) * 140.0f, (proj.vel.y / vLen) * 140.0f};
            }
            proj.active = false;
            events.playerHit = true;
            events.lastHitPos = proj.pos;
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
