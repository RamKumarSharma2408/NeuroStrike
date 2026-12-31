#pragma once

#include "ai/Guard.hpp"
#include "combat/CombatConfig.hpp"
#include "world/PropSystem.hpp"
#include "world/collision.h"

#include <string>
#include <unordered_set>
#include <vector>

namespace neurostrike {

struct Projectile {
    Vec2 pos{0.0f, 0.0f};
    Vec2 vel{0.0f, 0.0f};
    int damage = 25;
    bool fromPlayer = true;
    bool active = true;
};

struct Decoy {
    Vec2 pos{0.0f, 0.0f};
    Vec2 vel{0.0f, 0.0f};
    float travelLeft = 0.0f;
    float pulseTimer = 0.0f;
    bool landed = false;
    bool active = true;
};

struct Pickup {
    PickupType type = PickupType::Ammo;
    NS_RectF rect{0.0f, 0.0f, 20.0f, 20.0f};
    int amount = 10;
    bool active = true;
};

struct PlayerCombatStats {
    int health = 100;
    int maxHealth = 100;
    int ammo = 30;
    int maxAmmo = 48;
    WeaponType weapon = WeaponType::SilencedPistol;
    float fireCooldown = 0.0f;
    float decoyCooldown = 0.0f;
    float hitFlashTimer = 0.0f;
    float muzzleFlashTimer = 0.0f;
    Vec2 muzzleDir{1.0f, 0.0f};

    void takeDamage(int amount);
    void heal(int amount);
    void addAmmo(int amount);
    bool isAlive() const { return health > 0; }
};

struct CombatStepEvents {
    bool playerHit = false;
    bool guardHit = false;
    bool guardKilled = false;
    bool waveSpawned = false;
    bool pickupCollected = false;
    bool decoyLanded = false;
    bool explosionTriggered = false;
    bool glassBroken = false;
    Vec2 lastHitPos{0.0f, 0.0f};
    Vec2 lastPlayerKnockback{0.0f, 0.0f};
    Vec2 decoyNoisePos{0.0f, 0.0f};
    float decoyNoiseRadius = 0.0f;
    Vec2 explosionPos{0.0f, 0.0f};
    Vec2 glassPos{0.0f, 0.0f};
};

/**
 * Manages weapons, projectiles, decoys, player/guard damage, pickups,
 * guard return fire, and reinforcement waves without any SDL dependency.
 */
class CombatSystem {
public:
    void init(const CombatConfig& config, const std::vector<PickupDef>& pickups, int tileSize);
    void applyUpgrade(const std::string& upgradeKey);
    void setWeapon(WeaponType weapon) { player_.weapon = weapon; }
    void damagePlayer(int amount) { player_.takeDamage(amount); }
    void healPlayer(int amount) { player_.heal(amount); }
    float currentWeaponNoiseRadius() const;

    bool tryPlayerFire(Vec2 origin, Vec2 aimDir);
    bool tryThrowDecoy(Vec2 origin, Vec2 aimDir);

    CombatStepEvents update(float dt,
                            const NS_TileGrid& grid,
                            const NS_RectF& playerRect,
                            Vec2 playerCenter,
                            std::vector<Guard>& guards,
                            bool inCombat,
                            std::vector<WorldProp>* props = nullptr);

    const PlayerCombatStats& player() const { return player_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const std::vector<Decoy>& decoys() const { return decoys_; }
    const std::vector<Pickup>& pickups() const { return pickups_; }
    int wavesSpawned() const { return wavesSpawned_; }

private:
    void spawnWave(Vec2 playerCenter, std::vector<Guard>& guards);

    CombatConfig config_;
    int tileSize_ = 48;
    PlayerCombatStats player_;
    std::vector<Projectile> projectiles_;
    std::vector<Decoy> decoys_;
    std::vector<Pickup> pickups_;

    float waveTimer_ = 0.0f;
    int wavesSpawned_ = 0;
    std::unordered_set<std::string> appliedUpgrades_;
};

}  // namespace neurostrike
