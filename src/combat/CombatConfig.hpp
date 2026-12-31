#pragma once

#include "ai/Pathfinder.hpp"

#include <vector>

namespace neurostrike {

enum class PickupType {
    Health,
    Ammo
};

enum class WeaponType {
    SilencedPistol = 0,
    Rifle = 1,
    Shotgun = 2
};

struct PickupDef {
    PickupType type = PickupType::Ammo;
    int tileX = 1;
    int tileY = 1;
    int amount = 10;
};

struct CombatConfig {
    int playerMaxHealth = 100;
    int playerStartAmmo = 30;
    int playerMaxAmmo = 48;
    int playerBulletDamage = 35;
    float playerBulletSpeed = 620.0f;
    float playerFireCooldown = 0.20f;

    int guardMaxHealth = 70;
    int guardBulletDamage = 15;
    float guardBulletSpeed = 380.0f;
    float guardFireCooldown = 0.85f;

    int waveSize = 2;
    float waveInterval = 8.0f;
    int maxWaves = 2;
    std::vector<Vec2> waveSpawns;
};

}  // namespace neurostrike
