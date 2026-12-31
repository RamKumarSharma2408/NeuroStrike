#include "combat/CombatSystem.hpp"
#include "core/GameStateManager.hpp"

#include "TestMacros.hpp"
#include <iostream>
#include <vector>

namespace {

void testDamageAndPickups() {
    neurostrike::CombatConfig cfg;
    cfg.playerMaxHealth = 100;
    cfg.playerStartAmmo = 10;
    cfg.playerMaxAmmo = 20;
    cfg.guardMaxHealth = 60;

    std::vector<neurostrike::PickupDef> pickups = {
        {neurostrike::PickupType::Health, 1, 1, 30},
        {neurostrike::PickupType::Ammo, 2, 1, 15}
    };

    neurostrike::CombatSystem combat;
    combat.init(cfg, pickups, 48);

    // 3x3 open room
    const int tiles[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    const NS_TileGrid grid{tiles, 3, 3, 48};

    // Guard takes damage and dies when health reaches 0
    neurostrike::GuardSpawnDef gdef;
    gdef.patrolTiles = {{2.0f, 2.0f}};
    std::vector<neurostrike::Guard> guards(1);
    guards[0].init(gdef, 48, cfg.guardMaxHealth);

    guards[0].takeDamage(40);
    TEST_CHECK(guards[0].health() == 20);
    TEST_CHECK(guards[0].isAlive());
    guards[0].takeDamage(50);
    TEST_CHECK(guards[0].health() == 0);
    TEST_CHECK(!guards[0].isAlive());

    // Simulate player taking damage via enemy projectile
    const NS_RectF playerAtHealthPickup{52.0f, 52.0f, 28.0f, 28.0f};
    const neurostrike::Vec2 playerCenter{66.0f, 66.0f};
    combat.update(0.016f, grid, playerAtHealthPickup, playerCenter, guards, false);
    TEST_CHECK(guards.empty());  // dead guard cleaned up
    // Player at full health should NOT consume health pickup
    TEST_CHECK(combat.pickups()[0].active);

    // Ammo pickup at tile (2, 1) -> center ~(120, 72)
    const NS_RectF playerAtAmmoPickup{105.0f, 56.0f, 28.0f, 28.0f};
    combat.update(0.016f, grid, playerAtAmmoPickup, {119.0f, 70.0f}, guards, false);
    TEST_CHECK(combat.player().ammo == 20);  // clamped to maxAmmo (20)
    TEST_CHECK(!combat.pickups()[1].active);
}

void testAmmoAndWallBlockedProjectiles() {
    neurostrike::CombatConfig cfg;
    cfg.playerStartAmmo = 2;
    cfg.playerMaxAmmo = 10;
    cfg.playerFireCooldown = 0.0f;
    cfg.playerBulletSpeed = 400.0f;
    cfg.playerBulletDamage = 40;

    neurostrike::CombatSystem combat;
    combat.init(cfg, {}, 48);

    // 4x1 corridor with a wall at x=2
    const int tiles[4] = {0, 0, 1, 0};
    const NS_TileGrid grid{tiles, 4, 1, 48};

    // Guard behind wall at tile (3, 0)
    neurostrike::GuardSpawnDef gdef;
    gdef.patrolTiles = {{3.0f, 0.0f}};
    std::vector<neurostrike::Guard> guards(1);
    guards[0].init(gdef, 48, 80);

    // Fire 2 shots right toward the wall
    TEST_CHECK(combat.tryPlayerFire({24.0f, 24.0f}, {1.0f, 0.0f}));
    TEST_CHECK(combat.player().ammo == 1);
    TEST_CHECK(combat.tryPlayerFire({24.0f, 24.0f}, {1.0f, 0.0f}));
    TEST_CHECK(combat.player().ammo == 0);
    // 3rd shot fails with empty ammo
    TEST_CHECK(!combat.tryPlayerFire({24.0f, 24.0f}, {1.0f, 0.0f}));

    // Advance simulation so bullets hit the wall at x=96
    const NS_RectF playerRect{10.0f, 10.0f, 28.0f, 28.0f};
    for (int i = 0; i < 20; ++i) {
        combat.update(0.02f, grid, playerRect, {24.0f, 24.0f}, guards, false);
    }

    TEST_CHECK(combat.projectiles().empty());
    TEST_CHECK(guards[0].health() == 80);  // wall blocked the bullets
}

void testAlertDecayExitsCombat() {
    neurostrike::GameStateManager gsm;
    neurostrike::GuardSpawnDef gdef;
    gdef.patrolTiles = {{1.0f, 1.0f}};

    neurostrike::Guard guard;
    guard.init(gdef, 48, 70);
    guard.forceCombat({200.0f, 200.0f});
    TEST_CHECK(guard.alertState() == neurostrike::AlertState::Combat);
    gsm.setState(neurostrike::GameState::Combat);

    // 3x3 open grid; player far away / out of sight and silent
    const int tiles[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    const NS_TileGrid grid{tiles, 3, 3, 48};

    // Decay over time when player evades
    for (int i = 0; i < 100; ++i) {
        guard.update(0.1f, grid, {500.0f, 500.0f}, 0.0f);
    }

    TEST_CHECK(guard.alertState() == neurostrike::AlertState::Idle);
    if (guard.alertState() != neurostrike::AlertState::Combat) {
        gsm.setState(neurostrike::GameState::Explore);
    }
    TEST_CHECK(gsm.state() == neurostrike::GameState::Explore);
}

}  // namespace

int main() {
    testDamageAndPickups();
    testAmmoAndWallBlockedProjectiles();
    testAlertDecayExitsCombat();
    std::cout << "All Milestone 3 combat (damage, ammo, alert decay) tests passed!\n";
    return 0;
}
