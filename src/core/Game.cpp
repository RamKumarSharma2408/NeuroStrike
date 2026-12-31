#include "core/Game.hpp"
#include "ai/los.h"
#include "ui/BitmapFont.hpp"
#include "ui/MenuRenderer.hpp"
#include "ui/PuzzleRenderer.hpp"

#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>

namespace neurostrike {

namespace {

std::string resolveDataPath(const std::string& requested, const std::string& subPath) {
    if (std::filesystem::exists(requested)) {
        return requested;
    }
#ifdef NEUROSTRIKE_SOURCE_DATA_DIR
    std::filesystem::path fallback = std::filesystem::path(NEUROSTRIKE_SOURCE_DATA_DIR) / subPath;
    if (std::filesystem::exists(fallback)) {
        return fallback.string();
    }
#endif
    return requested;
}

SDL_Color colorForAlertState(AlertState state) {
    switch (state) {
        case AlertState::Idle:
            if (state == AlertState::Idle) {
        return SDL_Color{210, 232, 242, 255};
    }
    return SDL_Color{185, 220, 235, 255};
        case AlertState::Suspicious:
            return SDL_Color{245, 210, 60, 255};
        case AlertState::Alert:
            return SDL_Color{245, 130, 40, 255};
        case AlertState::Combat:
            return SDL_Color{235, 60, 60, 255};
    }
    if (state == AlertState::Idle) {
        return SDL_Color{210, 232, 242, 255};
    }
    return SDL_Color{185, 220, 235, 255};
}

void drawCircleOutline(SDL_Renderer* renderer, float cx, float cy, float radius, int segments) {
    if (radius <= 0.0f || segments < 8) {
        return;
    }
    constexpr float kTwoPi = 6.28318530718f;
    for (int i = 0; i < segments; ++i) {
        const float a0 = (static_cast<float>(i) / static_cast<float>(segments)) * kTwoPi;
        const float a1 = (static_cast<float>(i + 1) / static_cast<float>(segments)) * kTwoPi;
        SDL_RenderDrawLineF(renderer,
                            cx + std::cos(a0) * radius,
                            cy + std::sin(a0) * radius,
                            cx + std::cos(a1) * radius,
                            cy + std::sin(a1) * radius);
    }
}

SDL_Rect worldToScreenRect(float wx, float wy, float ww, float wh, float camX, float camY, float zoom) {
    return SDL_Rect{
        static_cast<int>(std::lround((wx - camX) * zoom)),
        static_cast<int>(std::lround((wy - camY) * zoom)),
        std::max(1, static_cast<int>(std::lround(ww * zoom))),
        std::max(1, static_cast<int>(std::lround(wh * zoom)))
    };
}

void drawSoftShadow(SDL_Renderer* renderer,
                    SDL_Texture* shadowTex,
                    float wx,
                    float wy,
                    float ww,
                    float wh,
                    float camX,
                    float camY,
                    float zoom,
                    Uint8 alpha = 145) {
    if (shadowTex == nullptr) return;
    SDL_SetTextureAlphaMod(shadowTex, alpha);
    const SDL_Rect sr = worldToScreenRect(
        wx + ww * 0.10f, wy + wh * 0.22f, ww * 1.05f, wh * 0.90f, camX, camY, zoom);
    SDL_RenderCopy(renderer, shadowTex, nullptr, &sr);
}

float rotateAngleSmooth(float currentRad, float targetRad, float maxStepRad) {
    float diff = targetRad - currentRad;
    while (diff > 3.14159265f) diff -= 6.28318530f;
    while (diff < -3.14159265f) diff += 6.28318530f;
    if (std::abs(diff) <= maxStepRad) return targetRad;
    return currentRad + (diff > 0.0f ? maxStepRad : -maxStepRad);
}

void drawStridingLegs(SDL_Renderer* renderer,
                      float cx,
                      float cy,
                      float facingRad,
                      float stridePhase,
                      float speedRatio,
                      float camX,
                      float camY,
                      float zoom,
                      SDL_Color legColor) {
    const float fx = std::cos(facingRad);
    const float fy = std::sin(facingRad);
    const float rx = -fy;
    const float ry = fx;
    const float stride = std::sin(stridePhase) * 8.5f * std::clamp(speedRatio, 0.0f, 1.2f);
    const float hipOffset = 5.5f;

    for (int side = -1; side <= 1; side += 2) {
        const float footFwd = (side < 0) ? stride : -stride;
        const float lx = cx + rx * (hipOffset * static_cast<float>(side)) + fx * footFwd;
        const float ly = cy + ry * (hipOffset * static_cast<float>(side)) + fy * footFwd;
        const float sx = (lx - camX) * zoom;
        const float sy = (ly - camY) * zoom;
        const float halfL = 5.2f * zoom;
        const float halfW = 3.2f * zoom;

        const SDL_FPoint p0{sx - fx * halfL - rx * halfW, sy - fy * halfL - ry * halfW};
        const SDL_FPoint p1{sx + fx * halfL - rx * halfW, sy + fy * halfL - ry * halfW};
        const SDL_FPoint p2{sx + fx * halfL + rx * halfW, sy + fy * halfL + ry * halfW};
        const SDL_FPoint p3{sx - fx * halfL + rx * halfW, sy - fy * halfL + ry * halfW};
        const std::array<SDL_Vertex, 6> verts{
            SDL_Vertex{p0, legColor, {0.0f, 0.0f}},
            SDL_Vertex{p1, legColor, {0.0f, 0.0f}},
            SDL_Vertex{p2, legColor, {0.0f, 0.0f}},
            SDL_Vertex{p0, legColor, {0.0f, 0.0f}},
            SDL_Vertex{p2, legColor, {0.0f, 0.0f}},
            SDL_Vertex{p3, legColor, {0.0f, 0.0f}}
        };
        SDL_RenderGeometry(renderer, nullptr, verts.data(), 6, nullptr, 0);
    }
}

void drawSlashArc(SDL_Renderer* renderer,
                  float cx,
                  float cy,
                  float dirRad,
                  float progress,
                  float camX,
                  float camY,
                  float zoom,
                  SDL_Color slashCol = SDL_Color{165, 255, 235, 235}) {
    constexpr int kSegs = 12;
    const float sx = (cx - camX) * zoom;
    const float sy = (cy - camY) * zoom;
    const float innerR = 16.0f * zoom;
    const float outerR = 36.0f * zoom;
    const float arcStart = dirRad - 1.25f;
    const float arcEnd = dirRad - 1.25f + 2.50f * std::clamp(progress, 0.0f, 1.0f);
    const Uint8 alpha = static_cast<Uint8>(std::clamp((1.0f - progress * 0.5f) * static_cast<float>(slashCol.a), 0.0f, 255.0f));
    const SDL_Color outerCol{slashCol.r, slashCol.g, slashCol.b, alpha};
    const SDL_Color innerCol{slashCol.r, slashCol.g, slashCol.b, 0};

    std::array<SDL_Vertex, kSegs * 6> verts{};
    for (int i = 0; i < kSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(kSegs);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(kSegs);
        const float a0 = arcStart + (arcEnd - arcStart) * t0;
        const float a1 = arcStart + (arcEnd - arcStart) * t1;
        const SDL_FPoint i0{sx + std::cos(a0) * innerR, sy + std::sin(a0) * innerR};
        const SDL_FPoint o0{sx + std::cos(a0) * outerR, sy + std::sin(a0) * outerR};
        const SDL_FPoint o1{sx + std::cos(a1) * outerR, sy + std::sin(a1) * outerR};
        const SDL_FPoint i1{sx + std::cos(a1) * innerR, sy + std::sin(a1) * innerR};
        const size_t b = static_cast<size_t>(i) * 6;
        verts[b + 0] = SDL_Vertex{i0, innerCol, {0.0f, 0.0f}};
        verts[b + 1] = SDL_Vertex{o0, outerCol, {0.0f, 0.0f}};
        verts[b + 2] = SDL_Vertex{o1, outerCol, {0.0f, 0.0f}};
        verts[b + 3] = SDL_Vertex{i0, innerCol, {0.0f, 0.0f}};
        verts[b + 4] = SDL_Vertex{o1, outerCol, {0.0f, 0.0f}};
        verts[b + 5] = SDL_Vertex{i1, innerCol, {0.0f, 0.0f}};
    }
    SDL_RenderGeometry(renderer, nullptr, verts.data(), static_cast<int>(verts.size()), nullptr, 0);
}

const char* guardTextureKey(GuardArchetype arch) {
    switch (arch) {
        case GuardArchetype::Heavy:  return "soldier_machine";
        case GuardArchetype::Sniper: return "survivor_gun";
        case GuardArchetype::Drone:  return "robot_gun";
        case GuardArchetype::Boss:   return "manblue_gun";
        case GuardArchetype::Patrol:
        default:                     return "soldier_gun";
    }
}

float guardScaleFactor(GuardArchetype arch) {
    switch (arch) {
        case GuardArchetype::Heavy: return 1.18f;
        case GuardArchetype::Boss:  return 1.24f;
        default:                    return 1.0f;
    }
}

void drawHudBar(SDL_Renderer* renderer, int x, int y, int w, int h, float ratio, SDL_Color fillCol) {
    SDL_Rect bg{x - 2, y - 2, w + 4, h + 4};
    SDL_SetRenderDrawColor(renderer, 12, 14, 18, 210);
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, 180, 190, 205, 220);
    SDL_RenderDrawRect(renderer, &bg);

    const int fillW = static_cast<int>(std::lround(static_cast<float>(w) * std::clamp(ratio, 0.0f, 1.0f)));
    if (fillW > 0) {
        SDL_Rect fill{x, y, fillW, h};
        SDL_SetRenderDrawColor(renderer, fillCol.r, fillCol.g, fillCol.b, 240);
        SDL_RenderFillRect(renderer, &fill);
    }
}

}  // namespace

bool Game::init(const std::string& /*levelPath*/, std::string& outError) {
    const std::string resolvedPuzzles =
        resolveDataPath("data/puzzles/mission_puzzles.json", "puzzles/mission_puzzles.json");
    if (!puzzleFactory_.loadConfig(resolvedPuzzles, outError)) {
        return false;
    }

    const std::string resolvedLogic =
        resolveDataPath("data/puzzles/upgrade_logic.json", "puzzles/upgrade_logic.json");
    if (!puzzleFactory_.loadLogicGridBank(resolvedLogic, outError)) {
        return false;
    }

    const std::string resolvedDialogue =
        resolveDataPath("data/dialogue/lines.json", "dialogue/lines.json");
    if (!dialogue_.loadLines(resolvedDialogue, outError)) {
        return false;
    }

    hasSaveFile_ = SaveManager::load(savePath_, saveData_);

    if (!loadLevel(1, outError)) {
        return false;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        outError = std::string("SDL_Init failed: ") + SDL_GetError();
        return false;
    }
    sdlInitialized_ = true;

    constexpr int kWinW = 1280;
    constexpr int kWinH = 720;
    camera_ = Camera{kWinW, kWinH};

    Uint32 winFlags = SDL_WINDOW_SHOWN;
    if (saveData_.fullscreen) {
        winFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }
    window_.reset(SDL_CreateWindow(
        "NeuroStrike: Operation Blackout",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        kWinW,
        kWinH,
        winFlags));
    if (!window_) {
        outError = std::string("SDL_CreateWindow failed: ") + SDL_GetError();
        return false;
    }

    renderer_.reset(SDL_CreateRenderer(
        window_.get(),
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));
    if (!renderer_) {
        outError = std::string("SDL_CreateRenderer failed: ") + SDL_GetError();
        return false;
    }
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);

    lightMap_.reset(SDL_CreateTexture(renderer_.get(),
                                      SDL_PIXELFORMAT_RGBA8888,
                                      SDL_TEXTUREACCESS_TARGET,
                                      camera_.viewWidth(),
                                      camera_.viewHeight()));
    if (lightMap_) {
        SDL_SetTextureBlendMode(lightMap_.get(), SDL_BLENDMODE_MOD);
    }

    assets_.init(renderer_.get());
    assets_.setSfxVolume(saveData_.sfxVolume);
    assets_.setMusicVolume(saveData_.musicVolume);

    stateManager_.setScreen(ScreenMode::Splash);
    splashClock_ = 0.0f;
    menuSelection_ = 0;
    running_ = true;
    return true;
}

bool Game::loadLevel(int levelNum, std::string& outError) {
    specialLevelMode_ = 0;
    activeVivaQuestion_ = -1;
    currentLevel_ = std::clamp(levelNum, 1, maxLevels_);
    const std::string sub = "levels/level" + std::to_string(currentLevel_) + ".json";
    const std::string resolved = resolveDataPath("data/" + sub, sub);
    if (!tileMap_.loadFromFile(resolved, outError)) {
        return false;
    }
    resetLevel();
    if (!tileMap_.briefingText().empty()) {
        stateManager_.setScreen(ScreenMode::Briefing);
    }
    return true;
}

void Game::loadSpecialLevel(const std::string& subPath, int specialId) {
    std::string err;
    const std::string resolved = resolveDataPath("data/" + subPath, subPath);
    if (tileMap_.loadFromFile(resolved, err)) {
        specialLevelMode_ = specialId;
        activeVivaQuestion_ = -1;
        resetLevel();
        stateManager_.setScreen(ScreenMode::Playing);
    }
}

void Game::resetLevel() {
    const float ts = static_cast<float>(tileMap_.tileSize());
    playerRect_.w = ts * 0.58f;
    playerRect_.h = ts * 0.58f;
    playerRect_.x = static_cast<float>(tileMap_.spawnTileX()) * ts + (ts - playerRect_.w) * 0.5f;
    playerRect_.y = static_cast<float>(tileMap_.spawnTileY()) * ts + (ts - playerRect_.h) * 0.5f;

    guards_.clear();
    fallenBodies_.clear();
    const int baseGuardHp = tileMap_.combatConfig().guardMaxHealth;
    const int diffGuardHp = (saveData_.difficulty == 0) ? static_cast<int>(baseGuardHp * 0.75f)
                            : (saveData_.difficulty == 2) ? static_cast<int>(baseGuardHp * 1.25f)
                                                          : baseGuardHp;
    const float diffSpeedScale = (saveData_.difficulty == 0) ? 0.85f
                                 : (saveData_.difficulty == 2) ? 1.15f
                                                               : 1.0f;
    const char* guardNames[4] = {"MILLER", "VANCE", "KOVACS", "SATO"};
    const char* guardHabits[4] = {"SMOKE", "STRETCH", "YAWN", "RADIO"};
    size_t gIdx = 0;
    for (const auto& spawn : tileMap_.guardSpawns()) {
        GuardSpawnDef scaled = spawn;
        scaled.speed *= diffSpeedScale;
        scaled.visionRange *= diffSpeedScale;
        Guard guard;
        guard.init(scaled, tileMap_.tileSize(), diffGuardHp);
        if (spawn.archetype == GuardArchetype::Boss) {
            guard.setIdentity(specialLevelMode_ == 6 ? "VIVA EXAMINER" : "KAELEN", "COMMAND");
        } else if (gIdx == 0 && specialLevelMode_ == 0 && currentLevel_ >= 1 && currentLevel_ <= 4) {
            const char* teamGuards[4] = {"Officer Ram", "Guard Nidhish", "Guard Nishant", "Officer Praveen"};
            guard.setIdentity(teamGuards[currentLevel_ - 1], "COFFEE");
        } else {
            guard.setIdentity(guardNames[gIdx % 4], guardHabits[gIdx % 4]);
        }
        guards_.push_back(std::move(guard));
        ++gIdx;
    }

    interactables_.clear();
    for (const auto& def : tileMap_.interactableDefs()) {
        WorldInteractable item;
        item.def = def;
        item.solved = false;
        if (def.kind == InteractableKind::Door) {
            tileMap_.setTileAt(def.tileX, def.tileY, 1);
        }
        interactables_.push_back(std::move(item));
    }
    activeInteractableIndex_ = -1;

    upgradeStations_.clear();
    for (const auto& def : tileMap_.upgradeStationDefs()) {
        WorldUpgradeStation st;
        st.def = def;
        st.unlocked = (saveData_.unlockedUpgrades.find(def.upgradeKey) != saveData_.unlockedUpgrades.end());
        upgradeStations_.push_back(std::move(st));
    }
    activeUpgradeIndex_ = -1;

    combat_.init(tileMap_.combatConfig(), tileMap_.pickupDefs(), tileMap_.tileSize());
    for (const auto& upg : saveData_.unlockedUpgrades) {
        combat_.applyUpgrade(upg);
    }

    cameras_.clear();
    for (const auto& cdef : tileMap_.cameraDefs()) {
        WorldCamera wc;
        wc.def = cdef;
        wc.currentAngleRad = cdef.baseAngleDeg * (3.14159265f / 180.0f);
        cameras_.push_back(wc);
    }

    lasers_.clear();
    for (const auto& ldef : tileMap_.laserDefs()) {
        WorldLaser wl;
        wl.def = ldef;
        lasers_.push_back(wl);
    }
    laserDamageCooldown_ = 0.0f;

    props_.clear();
    for (const auto& pdef : tileMap_.propDefs()) {
        WorldProp wp;
        wp.kind = pdef.kind;
        const float px = static_cast<float>(pdef.tileX) * ts;
        const float py = static_cast<float>(pdef.tileY) * ts;
        if (pdef.kind == PropKind::Vehicle) {
            wp.rect = NS_RectF{px, py, ts * 2.0f, ts};
            wp.destructible = false;
            wp.hp = 9999;
        } else if (pdef.kind == PropKind::ExplosiveBarrel) {
            wp.rect = NS_RectF{px + 8.0f, py + 8.0f, ts - 16.0f, ts - 16.0f};
            wp.destructible = true;
            wp.hp = 30;
        } else if (pdef.kind == PropKind::Glass) {
            wp.rect = NS_RectF{px, py + 12.0f, ts, ts - 24.0f};
            wp.destructible = true;
            wp.hp = 10;
        } else if (pdef.kind == PropKind::Crate) {
            wp.rect = NS_RectF{px + 6.0f, py + 6.0f, ts - 12.0f, ts - 12.0f};
            wp.destructible = true;
            wp.hp = 60;
        } else {
            wp.rect = NS_RectF{px + 6.0f, py + 6.0f, ts - 12.0f, ts - 12.0f};
            wp.destructible = false;
        }
        props_.push_back(wp);
    }
    lamps_ = tileMap_.lampDefs();
    atmosphere_.init(camera_.viewWidth(), camera_.viewHeight(), tileMap_.isOutdoorRain());
    dialogue_.clear();
    dialogue_.trigger("vex", "intro", assets_);
    footprintTimer_ = 0.0f;
    ambientBarkTimer_ = 6.0f;
    playerRecoil_ = 0.0f;

    collectibles_.clear();
    for (const auto& c : tileMap_.collectibleDefs()) {
        collectibles_.push_back(WorldCollectible{
            (c.tileX + 0.5f) * ts, (c.tileY + 0.5f) * ts, c.value, c.isGem, false});
    }
    if (collectibles_.empty()) {
        // Place coins & gems along tactical routes
        for (const auto& p : tileMap_.pickupDefs()) {
            collectibles_.push_back(WorldCollectible{
                (static_cast<float>(p.tileX) + 0.5f) * ts,
                (static_cast<float>(p.tileY) + 0.5f) * ts, 10, false, false});
        }
        collectibles_.push_back(WorldCollectible{
            (static_cast<float>(tileMap_.width()) * 0.5f) * ts,
            (static_cast<float>(tileMap_.height()) * 0.5f) * ts, 25, true, false});
    }

    mines_.clear();
    for (const auto& m : tileMap_.mineDefs()) {
        mines_.push_back(WorldMine{m.tileX, m.tileY, false});
    }
    clickPath_.clear();
    hasClickTarget_ = false;

    playerVel_ = Vec2{0.0f, 0.0f};
    particles_.clear();
    stateManager_.resetForPlay();
    wasInCombat_ = false;
    playerInShadow_ = false;
    levelElapsedSec_ = 0.0f;
    levelDetections_ = 0;
    victoryClock_ = 0.0f;
    hitStopTimer_ = 0.0f;
    introFlyTimer_ = 1.25f;
    gunshotSoundTimer_ = 0.0f;
    screenShakeTimer_ = 0.0f;
    screenShakeIntensity_ = 0.0f;

    const int worldW = tileMap_.width() * tileMap_.tileSize();
    const int worldH = tileMap_.height() * tileMap_.tileSize();
    camera_.follow(static_cast<float>(worldW) * 0.5f,
                   static_cast<float>(worldH) * 0.5f,
                   worldW,
                   worldH);
}

void Game::startNewGame() {
    const int diff = saveData_.difficulty;
    const int sfx = saveData_.sfxVolume;
    const int mus = saveData_.musicVolume;
    const bool fs = saveData_.fullscreen;
    saveData_ = SaveData{};
    saveData_.currentLevel = 1;
    saveData_.difficulty = diff;
    saveData_.sfxVolume = sfx;
    saveData_.musicVolume = mus;
    saveData_.fullscreen = fs;
    SaveManager::save(savePath_, saveData_);
    hasSaveFile_ = true;

    std::string err;
    loadLevel(1, err);
}

void Game::switchSaveSlot(int slot) {
    saveSlot_ = ((slot - 1 + 3) % 3) + 1;
    savePath_ = "data/saves/slot" + std::to_string(saveSlot_) + ".json";
    hasSaveFile_ = SaveManager::load(savePath_, saveData_);
    assets_.setSfxVolume(saveData_.sfxVolume);
    assets_.setMusicVolume(saveData_.musicVolume);
}

void Game::toggleFullscreen() {
    saveData_.fullscreen = !saveData_.fullscreen;
    SDL_SetWindowFullscreen(window_.get(), saveData_.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    SaveManager::save(savePath_, saveData_);
}

char Game::computeRank() const {
    if (levelDetections_ == 0 && levelElapsedSec_ < 90.0f) return 'S';
    if (levelDetections_ <= 1 && levelElapsedSec_ < 150.0f) return 'A';
    if (levelDetections_ <= 3) return 'B';
    return 'C';
}

void Game::continueGame() {
    if (!hasSaveFile_) {
        return;
    }
    std::string err;
    loadLevel(saveData_.currentLevel, err);
}

void Game::run() {
    Uint64 lastCounter = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running_) {
        const Uint64 frameStart = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(static_cast<double>(frameStart - lastCounter) / freq);
        lastCounter = frameStart;
        dt = std::min(dt, 0.05f);

        handleEvents();
        update(dt);
        render();

        // Hold steady 60 FPS even if VSync is disabled on the host driver
        const double elapsedMs =
            static_cast<double>(SDL_GetPerformanceCounter() - frameStart) * 1000.0 / freq;
        if (elapsedMs < 16.0) {
            SDL_Delay(static_cast<Uint32>(16.0 - elapsedMs));
        }
    }

    assets_.shutdown();
    lightMap_.reset();
    renderer_.reset();
    window_.reset();
    if (sdlInitialized_) {
        SDL_Quit();
        sdlInitialized_ = false;
    }
}

bool Game::saveCurrentRenderBmp(const std::string& filePath) {
    const int w = camera_.viewWidth();
    const int h = camera_.viewHeight();
    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (surf == nullptr) {
        return false;
    }
    const bool ok = (SDL_RenderReadPixels(renderer_.get(), nullptr, SDL_PIXELFORMAT_ARGB8888,
                                          surf->pixels, surf->pitch) == 0) &&
                    (SDL_SaveBMP(surf, filePath.c_str()) == 0);
    SDL_FreeSurface(surf);
    return ok;
}

bool Game::captureAnimationStrips(const std::string& outDir, std::string& outError) {
    constexpr int kFrames = 8;
    constexpr int kCell = 96;
    constexpr int kW = kFrames * kCell;
    constexpr int kH = kCell;

    TexturePtr stripTex(SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_ARGB8888,
                                          SDL_TEXTUREACCESS_TARGET, kW, kH));
    if (!stripTex) {
        outError = "Failed to create animation strip texture";
        return false;
    }

    auto saveStrip = [&](const std::string& filename) -> bool {
        SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, kW, kH, 32, SDL_PIXELFORMAT_ARGB8888);
        if (surf == nullptr) return false;
        const bool ok = (SDL_RenderReadPixels(renderer_.get(), nullptr, SDL_PIXELFORMAT_ARGB8888,
                                              surf->pixels, surf->pitch) == 0) &&
                        (SDL_SaveBMP(surf, filename.c_str()) == 0);
        SDL_FreeSurface(surf);
        return ok;
    };

    SDL_Texture* hitmanSil = assets_.texture("hitman_silencer");
    SDL_Texture* hitmanHold = assets_.texture("hitman_hold");
    SDL_Texture* softLight = assets_.texture("soft_light");

    // 1. Walk strip: 8 frames of striding legs, bob & sway
    SDL_SetRenderTarget(renderer_.get(), stripTex.get());
    SDL_SetRenderDrawColor(renderer_.get(), 24, 34, 46, 255);
    SDL_RenderClear(renderer_.get());
    for (int i = 0; i < kFrames; ++i) {
        const float phase = (static_cast<float>(i) / static_cast<float>(kFrames)) * 6.28318530f;
        const float cx = static_cast<float>(i * kCell) + kCell * 0.5f;
        const float cy = kCell * 0.5f;
        drawStridingLegs(renderer_.get(), cx, cy, 0.0f, phase, 1.0f, 0.0f, 0.0f, 1.0f,
                         SDL_Color{20, 24, 32, 255});
        const int bob = static_cast<int>(std::lround(std::sin(phase * 2.0f) * 3.0f));
        const double sway = static_cast<double>(std::sin(phase) * 7.0f);
        SDL_Rect dst{static_cast<int>(cx) - 24, static_cast<int>(cy) - 24 + bob, 48, 48};
        SDL_RenderCopyEx(renderer_.get(), hitmanSil, nullptr, &dst, sway, nullptr, SDL_FLIP_NONE);
        SDL_SetRenderDrawColor(renderer_.get(), 65, 95, 125, 180);
        SDL_Rect border{i * kCell, 0, kCell, kH};
        SDL_RenderDrawRect(renderer_.get(), &border);
    }
    if (!saveStrip(outDir + "/walk_strip.bmp")) {
        SDL_SetRenderTarget(renderer_.get(), nullptr);
        outError = "Failed to save walk_strip.bmp";
        return false;
    }

    // 2. Shoot strip: 8 frames of recoil, muzzle flash, tracer, and shell casing
    SDL_SetRenderDrawColor(renderer_.get(), 24, 34, 46, 255);
    SDL_RenderClear(renderer_.get());
    for (int i = 0; i < kFrames; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kFrames - 1);
        const float cx = static_cast<float>(i * kCell) + kCell * 0.42f;
        const float cy = kCell * 0.5f;
        const float recoil = (i >= 1 && i <= 3) ? -7.0f * (1.0f - static_cast<float>(i - 1) * 0.3f) : 0.0f;
        drawStridingLegs(renderer_.get(), cx + recoil, cy, 0.0f, 0.5f, 0.2f, 0.0f, 0.0f, 1.0f,
                         SDL_Color{20, 24, 32, 255});
        SDL_Rect dst{static_cast<int>(cx + recoil) - 24, static_cast<int>(cy) - 24, 48, 48};
        SDL_RenderCopyEx(renderer_.get(), hitmanSil, nullptr, &dst, 0.0, nullptr, SDL_FLIP_NONE);
        if (i == 1 || i == 2) {
            SDL_SetTextureColorMod(softLight, 255, 235, 130);
            SDL_SetTextureAlphaMod(softLight, 230);
            SDL_Rect fr{static_cast<int>(cx + recoil) + 12, static_cast<int>(cy) - 14, 28, 28};
            SDL_RenderCopy(renderer_.get(), softLight, nullptr, &fr);
            SDL_SetTextureAlphaMod(softLight, 255);
        }
        if (i >= 1) {
            const float bx = cx + 22.0f + t * 28.0f;
            SDL_SetRenderDrawColor(renderer_.get(), 150, 248, 255, 255);
            SDL_Rect tr{static_cast<int>(bx), static_cast<int>(cy) - 2, 12, 4};
            SDL_RenderFillRect(renderer_.get(), &tr);
            SDL_SetRenderDrawColor(renderer_.get(), 230, 195, 75, 255);
            SDL_Rect cas{static_cast<int>(cx - 4.0f), static_cast<int>(cy + 10.0f + t * 18.0f), 4, 3};
            SDL_RenderFillRect(renderer_.get(), &cas);
        }
        SDL_SetRenderDrawColor(renderer_.get(), 65, 95, 125, 180);
        SDL_Rect border{i * kCell, 0, kCell, kH};
        SDL_RenderDrawRect(renderer_.get(), &border);
    }
    if (!saveStrip(outDir + "/shoot_strip.bmp")) {
        SDL_SetRenderTarget(renderer_.get(), nullptr);
        outError = "Failed to save shoot_strip.bmp";
        return false;
    }

    // 3. Takedown strip: 8 frames of lunge + hitman_hold + sweeping knife slash arc
    SDL_SetRenderDrawColor(renderer_.get(), 24, 34, 46, 255);
    SDL_RenderClear(renderer_.get());
    for (int i = 0; i < kFrames; ++i) {
        const float prog = static_cast<float>(i) / static_cast<float>(kFrames - 1);
        const float lunge = std::sin(prog * 3.14159265f) * 16.0f;
        const float cx = static_cast<float>(i * kCell) + kCell * 0.38f + lunge;
        const float cy = kCell * 0.5f;
        drawStridingLegs(renderer_.get(), cx, cy, 0.0f, prog * 3.14f, 1.1f, 0.0f, 0.0f, 1.0f,
                         SDL_Color{20, 24, 32, 255});
        SDL_Rect dst{static_cast<int>(cx) - 24, static_cast<int>(cy) - 24, 48, 48};
        SDL_RenderCopyEx(renderer_.get(), hitmanHold, nullptr, &dst, static_cast<double>(prog * 25.0f), nullptr, SDL_FLIP_NONE);
        if (i >= 1) {
            drawSlashArc(renderer_.get(), cx, cy, 0.0f, prog, 0.0f, 0.0f, 1.0f);
        }
        SDL_SetRenderDrawColor(renderer_.get(), 65, 95, 125, 180);
        SDL_Rect border{i * kCell, 0, kCell, kH};
        SDL_RenderDrawRect(renderer_.get(), &border);
    }
    const bool ok = saveStrip(outDir + "/takedown_strip.bmp");
    SDL_SetRenderTarget(renderer_.get(), nullptr);
    if (!ok) {
        outError = "Failed to save takedown_strip.bmp";
        return false;
    }
    return true;
}

bool Game::captureScreenshots(const std::string& outDir, std::string& outError) {
    try {
        std::filesystem::create_directories(outDir);
    } catch (const std::exception& e) {
        outError = e.what();
        return false;
    }

    stateManager_.setScreen(ScreenMode::Splash);
    splashClock_ = 2.0f;
    renderFrame();
    if (!saveCurrentRenderBmp(outDir + "/splash.bmp")) {
        outError = "Failed to save splash.bmp";
        return false;
    }

    stateManager_.setScreen(ScreenMode::Credits);
    creditsScrollY_ = 280.0f;
    renderFrame();
    if (!saveCurrentRenderBmp(outDir + "/credits.bmp")) {
        outError = "Failed to save credits.bmp";
        return false;
    }

    stateManager_.setScreen(ScreenMode::MainMenu);
    renderFrame();
    if (!saveCurrentRenderBmp(outDir + "/menu.bmp")) {
        outError = "Failed to save menu.bmp";
        return false;
    }

    for (int lvl = 1; lvl <= maxLevels_; ++lvl) {
        if (!loadLevel(lvl, outError)) {
            return false;
        }
        stateManager_.setScreen(ScreenMode::Playing);
        dialogue_.update(2.0f);
        camera_.setZoom(1.25f);
        const float worldW = static_cast<float>(tileMap_.width() * tileMap_.tileSize());
        const float worldH = static_cast<float>(tileMap_.height() * tileMap_.tileSize());
        camera_.follow(playerRect_.x + playerRect_.w * 0.5f,
                       playerRect_.y + playerRect_.h * 0.5f,
                       static_cast<int>(worldW), static_cast<int>(worldH));
        renderFrame();
        if (!saveCurrentRenderBmp(outDir + "/level" + std::to_string(lvl) + ".bmp")) {
            outError = "Failed to save level" + std::to_string(lvl) + ".bmp";
            return false;
        }

        // Full-map overview screenshot for Gate 2 verification
        const float fitZoom = std::min(static_cast<float>(camera_.viewWidth()) / std::max(1.0f, worldW),
                                       static_cast<float>(camera_.viewHeight()) / std::max(1.0f, worldH));
        camera_.setZoom(fitZoom);
        camera_.follow(worldW * 0.5f, worldH * 0.5f, static_cast<int>(worldW), static_cast<int>(worldH));
        renderFrame();
        if (!saveCurrentRenderBmp(outDir + "/level" + std::to_string(lvl) + "_full.bmp")) {
            outError = "Failed to save level" + std::to_string(lvl) + "_full.bmp";
            return false;
        }
        camera_.setZoom(1.25f);
    }

    if (!captureAnimationStrips(outDir, outError)) {
        return false;
    }

    assets_.shutdown();
    lightMap_.reset();
    renderer_.reset();
    window_.reset();
    if (sdlInitialized_) {
        SDL_Quit();
        sdlInitialized_ = false;
    }
    return true;
}

bool Game::runAutoplay(bool benchmark30, std::string& outError) {
    const int startLvl = 1;
    const int endLvl = benchmark30 ? 1 : maxLevels_;
    const int framesPerLvl = benchmark30 ? 120 : 90;

    for (int lvl = startLvl; lvl <= endLvl; ++lvl) {
        if (!loadLevel(lvl, outError)) {
            return false;
        }
        stateManager_.setScreen(ScreenMode::Playing);
        introFlyTimer_ = 0.0f;

        if (benchmark30) {
            while (guards_.size() < 30) {
                Guard g = guards_[guards_.size() % tileMap_.guardSpawns().size()];
                guards_.push_back(g);
            }
        }

        const Uint64 t0 = SDL_GetPerformanceCounter();
        const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
        for (int f = 0; f < framesPerLvl; ++f) {
            // Simulate click-move toward first unsolved objective
            if (f == 10 && !interactables_.empty()) {
                const float ts = static_cast<float>(tileMap_.tileSize());
                const Vec2 pc{playerRect_.x + playerRect_.w * 0.5f, playerRect_.y + playerRect_.h * 0.5f};
                const Vec2 target{(static_cast<float>(interactables_[0].def.tileX) + 0.5f) * ts,
                                  (static_cast<float>(interactables_[0].def.tileY) + 0.5f) * ts};
                const NS_TileGrid grid = tileMap_.gridView();
                clickPath_ = Pathfinder::findPath(grid, pc, target);
                hasClickTarget_ = !clickPath_.empty();
            }
            update(1.0f / 60.0f);
            renderFrame();
        }
        const double elapsedSec = static_cast<double>(SDL_GetPerformanceCounter() - t0) / freq;
        const double fps = static_cast<double>(framesPerLvl) / std::max(1e-6, elapsedSec);
        std::cout << "Autoplay Level " << lvl << " (" << guards_.size() << " guards): "
                  << framesPerLvl << " frames in " << elapsedSec << "s (" << fps << " FPS)\n";
    }

    assets_.shutdown();
    lightMap_.reset();
    renderer_.reset();
    window_.reset();
    if (sdlInitialized_) {
        SDL_Quit();
        sdlInitialized_ = false;
    }
    return true;
}

void Game::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running_ = false;
            continue;
        }

        const ScreenMode screen = stateManager_.screen();
        if (screen != ScreenMode::Playing && screen != ScreenMode::Dead) {
            handleMenuEvent(event);
            continue;
        }

        if (activeVivaQuestion_ >= 0 && event.type == SDL_KEYDOWN && event.key.repeat == 0) {
            const SDL_Keycode sym = event.key.keysym.sym;
            if (sym == SDLK_ESCAPE) {
                activeVivaQuestion_ = -1;
                continue;
            }
            int chosen = -1;
            if (sym == SDLK_1) chosen = 0;
            else if (sym == SDLK_2) chosen = 1;
            else if (sym == SDLK_3) chosen = 2;
            if (chosen >= 0) {
                const auto& qs = vivaQuestions();
                const auto& q = qs[static_cast<size_t>(activeVivaQuestion_)];
                if (chosen == q.correctIndex) {
                    if (activeInteractableIndex_ >= 0) {
                        interactables_[static_cast<size_t>(activeInteractableIndex_)].solved = true;
                    }
                    assets_.playSfx("puzzle_win");
                    dialogue_.showCustom("cipher", "CORRECT! AIML VIVA NODE CLEARED!", 3.0f);
                    activeVivaQuestion_ = -1;
                    activeInteractableIndex_ = -1;
                    if (allObjectivesComplete()) {
                        for (auto& g : guards_) g.setShielded(false);
                        dialogue_.showCustom("vex", "VIVA BOSS SHIELD DOWN! FINISH THE VIVA!", 4.0f);
                    }
                } else {
                    assets_.playSfx("ui_error");
                    dialogue_.showCustom("guard", "NOT QUITE! CHECK YOUR NOTES AND TRY AGAIN!", 3.0f);
                }
                continue;
            }
        }

        if (stateManager_.state() == GameState::TacticalPause ||
            stateManager_.state() == GameState::UpgradePuzzle) {
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                activeInteractableIndex_ = -1;
                activeUpgradeIndex_ = -1;
                stateManager_.setState(GameState::Explore);
                continue;
            }

            if (stateManager_.state() == GameState::TacticalPause &&
                activeInteractableIndex_ >= 0 &&
                interactables_[static_cast<size_t>(activeInteractableIndex_)].puzzle) {
                handlePuzzleEvent(event, *interactables_[static_cast<size_t>(activeInteractableIndex_)].puzzle);
            } else if (stateManager_.state() == GameState::UpgradePuzzle &&
                       activeUpgradeIndex_ >= 0 &&
                       upgradeStations_[static_cast<size_t>(activeUpgradeIndex_)].puzzle) {
                handlePuzzleEvent(event, *upgradeStations_[static_cast<size_t>(activeUpgradeIndex_)].puzzle);
            }
            continue;
        }

        if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                if (stateManager_.isPlayerDead()) {
                    stateManager_.setScreen(ScreenMode::MainMenu);
                    menuSelection_ = 0;
                } else {
                    stateManager_.setScreen(ScreenMode::Paused);
                    menuSelection_ = 0;
                }
            } else if (event.key.keysym.sym == SDLK_F1) {
                debugOverlay_ = !debugOverlay_;
            } else if (event.key.keysym.sym == SDLK_e && !stateManager_.isPlayerDead()) {
                tryInteract();
            } else if (event.key.keysym.sym == SDLK_f && !stateManager_.isPlayerDead()) {
                tryTakedown();
            } else if (event.key.keysym.sym == SDLK_q && !stateManager_.isPlayerDead()) {
                const Vec2 pc{playerRect_.x + playerRect_.w * 0.5f,
                              playerRect_.y + playerRect_.h * 0.5f};
                if (combat_.tryThrowDecoy(pc, aimDir_)) {
                    dialogue_.trigger("cipher", "decoy", assets_);
                }
            } else if (event.key.keysym.sym == SDLK_1 && !stateManager_.isPlayerDead()) {
                combat_.setWeapon(WeaponType::SilencedPistol);
            } else if (event.key.keysym.sym == SDLK_2 && !stateManager_.isPlayerDead()) {
                combat_.setWeapon(WeaponType::Rifle);
            } else if (event.key.keysym.sym == SDLK_3 && !stateManager_.isPlayerDead()) {
                combat_.setWeapon(WeaponType::Shotgun);
            } else if (event.key.keysym.sym == SDLK_r) {
                resetLevel();
            }
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT &&
                   !stateManager_.isPlayerDead()) {
            const float zoom = camera_.zoom();
            const float wx = static_cast<float>(event.button.x) / zoom + camera_.x();
            const float wy = static_cast<float>(event.button.y) / zoom + camera_.y();
            const Vec2 pc{playerRect_.x + playerRect_.w * 0.5f,
                          playerRect_.y + playerRect_.h * 0.5f};
            const NS_TileGrid grid = tileMap_.gridView();
            clickPath_ = Pathfinder::findPath(grid, pc, Vec2{wx, wy});
            if (!clickPath_.empty()) {
                clickTarget_ = clickPath_.back();
                hasClickTarget_ = true;
            }
        }
    }
}

void Game::handleMenuEvent(const SDL_Event& event) {
    const ScreenMode screen = stateManager_.screen();
    if (screen == ScreenMode::Splash) {
        if ((event.type == SDL_KEYDOWN && event.key.repeat == 0) ||
            event.type == SDL_MOUSEBUTTONDOWN) {
            stateManager_.setScreen(ScreenMode::MainMenu);
            assets_.playSfx("ui_confirm");
        }
        return;
    }
    if (screen == ScreenMode::Credits) {
        if ((event.type == SDL_KEYDOWN && event.key.repeat == 0 &&
             (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_RETURN ||
              event.key.keysym.sym == SDLK_SPACE)) ||
            event.type == SDL_MOUSEBUTTONDOWN) {
            stateManager_.setScreen(ScreenMode::MainMenu);
            assets_.playSfx("ui_click");
        }
        return;
    }

    const int itemCount = (screen == ScreenMode::MainMenu) ? 6
                          : (screen == ScreenMode::Paused) ? 7
                                                           : 1;

    if (event.type == SDL_MOUSEMOTION) {
        const int hit = MenuRenderer::hitTestButton(
            event.motion.x, event.motion.y, itemCount, camera_.viewWidth(), camera_.viewHeight());
        if (hit >= 0) {
            menuSelection_ = hit;
        }
    } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        const int hit = MenuRenderer::hitTestButton(
            event.button.x, event.button.y, itemCount, camera_.viewWidth(), camera_.viewHeight());
        if (hit >= 0) {
            menuSelection_ = hit;
            activateMenuSelection();
        }
    } else if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
        const SDL_Keycode sym = event.key.keysym.sym;
        if (sym == SDLK_F11) {
            toggleFullscreen();
        } else if (sym == SDLK_UP || sym == SDLK_w) {
            menuSelection_ = (menuSelection_ + itemCount - 1) % itemCount;
            assets_.playSfx("ui_click");
        } else if (sym == SDLK_DOWN || sym == SDLK_s) {
            menuSelection_ = (menuSelection_ + 1) % itemCount;
            assets_.playSfx("ui_click");
        } else if (screen == ScreenMode::MainMenu && (sym == SDLK_LEFT || sym == SDLK_RIGHT)) {
            if (menuSelection_ == 2) {
                switchSaveSlot(saveSlot_ + ((sym == SDLK_RIGHT) ? 1 : -1));
            } else if (menuSelection_ == 3) {
                saveData_.difficulty = (saveData_.difficulty + ((sym == SDLK_RIGHT) ? 1 : 2)) % 3;
            }
        } else if (screen == ScreenMode::Paused && (sym == SDLK_LEFT || sym == SDLK_RIGHT) &&
                   (menuSelection_ == 2 || menuSelection_ == 3)) {
            const int delta = (sym == SDLK_RIGHT) ? 10 : -10;
            if (menuSelection_ == 2) {
                saveData_.sfxVolume = std::clamp(saveData_.sfxVolume + delta, 0, 100);
                assets_.setSfxVolume(saveData_.sfxVolume);
            } else {
                saveData_.musicVolume = std::clamp(saveData_.musicVolume + delta, 0, 100);
                assets_.setMusicVolume(saveData_.musicVolume);
            }
            SaveManager::save(savePath_, saveData_);
        } else if (screen == ScreenMode::MainMenu && (sym == SDLK_1 || sym == SDLK_2)) {
            if (sym == SDLK_1) {
                const int nextSkin = (saveData_.equippedSkin + 1) % 3;
                const int cost = nextSkin * 30;
                if (saveData_.unlockedSkins.count(nextSkin) > 0) {
                    saveData_.equippedSkin = nextSkin;
                } else if (saveData_.coins >= cost) {
                    saveData_.coins -= cost;
                    saveData_.unlockedSkins.insert(nextSkin);
                    saveData_.equippedSkin = nextSkin;
                    assets_.playSfx("pickup");
                }
            } else {
                const int nextKnife = (saveData_.equippedKnife + 1) % 3;
                const int cost = nextKnife * 25;
                if (saveData_.unlockedKnives.count(nextKnife) > 0) {
                    saveData_.equippedKnife = nextKnife;
                } else if (saveData_.coins >= cost) {
                    saveData_.coins -= cost;
                    saveData_.unlockedKnives.insert(nextKnife);
                    saveData_.equippedKnife = nextKnife;
                    assets_.playSfx("pickup");
                }
            }
            SaveManager::save(savePath_, saveData_);
        } else if (sym == SDLK_RETURN || sym == SDLK_SPACE) {
            assets_.playSfx("ui_confirm");
            activateMenuSelection();
        } else if (sym == SDLK_ESCAPE && screen == ScreenMode::Paused) {
            stateManager_.setScreen(ScreenMode::Playing);
        } else if (screen == ScreenMode::MainMenu) {
            const SDL_Scancode sc = event.key.keysym.scancode;
            if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
                const char ch = static_cast<char>('A' + (sc - SDL_SCANCODE_A));
                if (ch == 'D' && EasterEggTracker::isDevRoomUnlocked(saveData_)) {
                    EasterEggTracker::discover("dev_room_visited", saveData_);
                    SaveManager::save(savePath_, saveData_);
                    assets_.playSfx("puzzle_win");
                    loadSpecialLevel("levels/level7_devroom.json", 7);
                    return;
                }
                const std::string code = easterEggs_.feedMenuChar(ch);
                if (code == "RAM") {
                    EasterEggTracker::discover("code_ram", saveData_);
                    saveData_.coins += 50;
                    menuToast_ = "CODE RAM: +50 COINS & TACTICAL BOOST!";
                    menuToastTimer_ = 4.0f;
                    assets_.playSfx("puzzle_win");
                } else if (code == "NIDHISH") {
                    EasterEggTracker::discover("code_nidhish", saveData_);
                    neonVision_ = !neonVision_;
                    menuToast_ = neonVision_ ? "CODE NIDHISH: NEON NIGHT VISION ON!" : "CODE NIDHISH: NEON VISION OFF!";
                    menuToastTimer_ = 4.0f;
                    assets_.playSfx("puzzle_win");
                } else if (code == "NISHANT") {
                    EasterEggTracker::discover("code_nishant", saveData_);
                    saveData_.unlockedKnives.insert(1);
                    saveData_.equippedKnife = 1;
                    menuToast_ = "CODE NISHANT: PLASMA KNIFE UNLOCKED!";
                    menuToastTimer_ = 4.0f;
                    assets_.playSfx("puzzle_win");
                } else if (code == "PRAVEEN") {
                    EasterEggTracker::discover("code_praveen", saveData_);
                    bonusMaxAmmo_ += 20;
                    menuToast_ = "CODE PRAVEEN: +20 MAX AMMO OVERCHARGE!";
                    menuToastTimer_ = 4.0f;
                    assets_.playSfx("puzzle_win");
                } else if (code == "NIET") {
                    EasterEggTracker::discover("code_niet", saveData_);
                    SaveManager::save(savePath_, saveData_);
                    assets_.playSfx("puzzle_win");
                    loadSpecialLevel("levels/level6_viva.json", 6);
                    return;
                }
                if (!code.empty()) {
                    SaveManager::save(savePath_, saveData_);
                }
            }
        }
    }
}

void Game::activateMenuSelection() {
    const ScreenMode screen = stateManager_.screen();
    if (screen == ScreenMode::MainMenu) {
        if (menuSelection_ == 0) {
            startNewGame();
        } else if (menuSelection_ == 1 && hasSaveFile_) {
            continueGame();
        } else if (menuSelection_ == 2) {
            switchSaveSlot(saveSlot_ + 1);
        } else if (menuSelection_ == 3) {
            saveData_.difficulty = (saveData_.difficulty + 1) % 3;
        } else if (menuSelection_ == 4) {
            creditsScrollY_ = 0.0f;
            stateManager_.setScreen(ScreenMode::Credits);
        } else if (menuSelection_ == 5) {
            running_ = false;
        }
    } else if (screen == ScreenMode::Paused) {
        if (menuSelection_ == 0) {
            stateManager_.setScreen(ScreenMode::Playing);
        } else if (menuSelection_ == 1) {
            resetLevel();
        } else if (menuSelection_ == 2) {
            saveData_.sfxVolume = (saveData_.sfxVolume + 10) % 110;
            assets_.setSfxVolume(saveData_.sfxVolume);
            SaveManager::save(savePath_, saveData_);
        } else if (menuSelection_ == 3) {
            saveData_.musicVolume = (saveData_.musicVolume + 10) % 110;
            assets_.setMusicVolume(saveData_.musicVolume);
            SaveManager::save(savePath_, saveData_);
        } else if (menuSelection_ == 4) {
            toggleFullscreen();
        } else if (menuSelection_ == 5) {
            stateManager_.setScreen(ScreenMode::MainMenu);
            menuSelection_ = 0;
        } else if (menuSelection_ == 6) {
            running_ = false;
        }
    } else if (screen == ScreenMode::LevelComplete) {
        std::string err;
        loadLevel(currentLevel_ + 1, err);
    } else if (screen == ScreenMode::Briefing) {
        stateManager_.setScreen(ScreenMode::Playing);
    } else if (screen == ScreenMode::CampaignComplete) {
        stateManager_.setScreen(ScreenMode::MainMenu);
        menuSelection_ = 0;
    }
}

void Game::handlePuzzleEvent(const SDL_Event& event, Puzzle& activePuzzle) {
    PuzzleInput input;
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        const SDL_Rect panel =
            PuzzleRenderer::panelRectFor(activePuzzle, camera_.viewWidth(), camera_.viewHeight());
        input.clicked = true;
        input.clickX = event.button.x - panel.x;
        input.clickY = event.button.y - panel.y;
    } else if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
        const SDL_Keycode sym = event.key.keysym.sym;
        switch (sym) {
            case SDLK_UP: input.key = PuzzleKey::Up; break;
            case SDLK_DOWN: input.key = PuzzleKey::Down; break;
            case SDLK_LEFT: input.key = PuzzleKey::Left; break;
            case SDLK_RIGHT: input.key = PuzzleKey::Right; break;
            case SDLK_SPACE: case SDLK_RETURN: input.key = PuzzleKey::Action; break;
            case SDLK_BACKSPACE: input.key = PuzzleKey::Backspace; break;
            case SDLK_1: case SDLK_KP_1: input.key = PuzzleKey::Num1; input.textChar = '1'; break;
            case SDLK_2: case SDLK_KP_2: input.key = PuzzleKey::Num2; input.textChar = '2'; break;
            case SDLK_3: case SDLK_KP_3: input.key = PuzzleKey::Num3; input.textChar = '3'; break;
            case SDLK_4: case SDLK_KP_4: input.key = PuzzleKey::Num4; input.textChar = '4'; break;
            case SDLK_MINUS: case SDLK_KP_MINUS: input.textChar = '-'; break;
            default: {
                const SDL_Scancode sc = event.key.keysym.scancode;
                if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
                    input.textChar = static_cast<char>('A' + (sc - SDL_SCANCODE_A));
                } else if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) {
                    input.textChar = static_cast<char>('1' + (sc - SDL_SCANCODE_1));
                } else if (sc == SDL_SCANCODE_0 || sc == SDL_SCANCODE_KP_0) {
                    input.textChar = '0';
                } else if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) {
                    input.textChar = static_cast<char>('1' + (sc - SDL_SCANCODE_KP_1));
                }
                break;
            }
        }
    }

    if (input.clicked || input.key != PuzzleKey::None || input.textChar != '\0') {
        activePuzzle.handleInput(input);
    }
}

int Game::findNearbyInteractable() const {
    const float ts = static_cast<float>(tileMap_.tileSize());
    const float px = playerRect_.x + playerRect_.w * 0.5f;
    const float py = playerRect_.y + playerRect_.h * 0.5f;
    const float maxDistSq = (ts * 1.65f) * (ts * 1.65f);

    int bestIdx = -1;
    float bestDistSq = maxDistSq;
    for (size_t i = 0; i < interactables_.size(); ++i) {
        if (interactables_[i].solved) {
            continue;
        }
        const float ix = (static_cast<float>(interactables_[i].def.tileX) + 0.5f) * ts;
        const float iy = (static_cast<float>(interactables_[i].def.tileY) + 0.5f) * ts;
        const float dx = ix - px;
        const float dy = iy - py;
        const float d2 = dx * dx + dy * dy;
        if (d2 <= bestDistSq) {
            bestDistSq = d2;
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

int Game::findNearbyUpgradeStation() const {
    const float ts = static_cast<float>(tileMap_.tileSize());
    const float px = playerRect_.x + playerRect_.w * 0.5f;
    const float py = playerRect_.y + playerRect_.h * 0.5f;
    const float maxDistSq = (ts * 1.65f) * (ts * 1.65f);

    int bestIdx = -1;
    float bestDistSq = maxDistSq;
    for (size_t i = 0; i < upgradeStations_.size(); ++i) {
        if (upgradeStations_[i].unlocked) {
            continue;
        }
        const float ix = (static_cast<float>(upgradeStations_[i].def.tileX) + 0.5f) * ts;
        const float iy = (static_cast<float>(upgradeStations_[i].def.tileY) + 0.5f) * ts;
        const float dx = ix - px;
        const float dy = iy - py;
        const float d2 = dx * dx + dy * dy;
        if (d2 <= bestDistSq) {
            bestDistSq = d2;
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

void Game::countObjectives(int& outSolved, int& outTotal) const {
    outSolved = 0;
    outTotal = 0;
    for (const auto& item : interactables_) {
        if (item.def.kind == InteractableKind::Terminal ||
            item.def.kind == InteractableKind::AlarmPanel) {
            ++outTotal;
            if (item.solved) {
                ++outSolved;
            }
        }
    }
}

bool Game::allObjectivesComplete() const {
    int solved = 0;
    int total = 0;
    countObjectives(solved, total);
    if (solved < total) {
        return false;
    }
    for (const auto& g : guards_) {
        if (g.isAlive() && g.archetype() == GuardArchetype::Boss) {
            return false;
        }
    }
    return true;
}

int Game::findTakedownTarget() const {
    const float maxDist = static_cast<float>(tileMap_.tileSize()) * 1.35f;
    const Vec2 pc{playerRect_.x + playerRect_.w * 0.5f, playerRect_.y + playerRect_.h * 0.5f};
    for (size_t i = 0; i < guards_.size(); ++i) {
        if (guards_[i].canBeTakedown(pc, maxDist)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void Game::tryTakedown() {
    const int idx = findTakedownTarget();
    if (idx < 0) {
        return;
    }
    const Vec2 pc{playerRect_.x + playerRect_.w * 0.5f, playerRect_.y + playerRect_.h * 0.5f};
    const auto& g = guards_[static_cast<size_t>(idx)];
    const Vec2 gc = g.center();
    const float dx = gc.x - pc.x;
    const float dy = gc.y - pc.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len > 1e-3f) {
        takedownLungeDir_ = Vec2{dx / len, dy / len};
    }
    takedownAnimTimer_ = 0.28f;
    hitStopTimer_ = 0.045f;
    saveData_.coins += 10;
    fallenBodies_.push_back(FallenBody{gc.x, gc.y, g.facingRad() + 1.57f, 10.0f, g.archetype()});
    guards_[static_cast<size_t>(idx)].takeDamage(9999);
    particles_.spawnBurst(gc.x, gc.y, 12, 110.0f, 0.35f, 4, SDL_Color{120, 235, 190, 255});
    assets_.playSfx("impact_heavy");
    dialogue_.trigger("cipher", "takedown", assets_);
}

Vec2 Game::nearestObjectiveTarget(Vec2 from) const {
    const float ts = static_cast<float>(tileMap_.tileSize());
    if (allObjectivesComplete()) {
        return Vec2{(static_cast<float>(tileMap_.extractionTileX()) + 0.5f) * ts,
                    (static_cast<float>(tileMap_.extractionTileY()) + 0.5f) * ts};
    }

    float bestD2 = 1e30f;
    Vec2 best{from.x + 100.0f, from.y};
    for (const auto& item : interactables_) {
        if (item.solved) continue;
        if (item.def.kind != InteractableKind::Terminal && item.def.kind != InteractableKind::AlarmPanel) {
            continue;
        }
        const float ix = (static_cast<float>(item.def.tileX) + 0.5f) * ts;
        const float iy = (static_cast<float>(item.def.tileY) + 0.5f) * ts;
        const float d2 = (ix - from.x) * (ix - from.x) + (iy - from.y) * (iy - from.y);
        if (d2 < bestD2) {
            bestD2 = d2;
            best = Vec2{ix, iy};
        }
    }
    return best;
}

void Game::tryInteract() {
    const int idx = findNearbyInteractable();
    if (idx >= 0) {
        if (specialLevelMode_ == 6) {
            activeInteractableIndex_ = idx;
            activeVivaQuestion_ = idx % static_cast<int>(vivaQuestions().size());
            assets_.playSfx("ui_click");
            return;
        }
        auto& item = interactables_[static_cast<size_t>(idx)];
        if (!item.puzzle) {
            item.puzzle = puzzleFactory_.create(item.def.puzzleType);
            item.puzzle->start(item.def.difficulty);
        }
        activeInteractableIndex_ = idx;
        stateManager_.setState(GameState::TacticalPause);
        return;
    }

    const int upgIdx = findNearbyUpgradeStation();
    if (upgIdx >= 0) {
        auto& st = upgradeStations_[static_cast<size_t>(upgIdx)];
        if (!st.puzzle) {
            st.puzzle = puzzleFactory_.create(st.def.puzzleType);
            st.puzzle->setUsedQuestionIds(&saveData_.usedQuestionIds);
            st.puzzle->start(st.def.difficulty);
        }
        activeUpgradeIndex_ = upgIdx;
        stateManager_.setState(GameState::UpgradePuzzle);
    }
}

void Game::update(float dt) {
    if (stateManager_.screen() == ScreenMode::Splash) {
        splashClock_ += dt;
        if (splashClock_ >= 4.8f) {
            stateManager_.setScreen(ScreenMode::MainMenu);
        }
        return;
    }
    if (stateManager_.screen() == ScreenMode::Credits) {
        creditsScrollY_ += dt * 42.0f;
        if (creditsScrollY_ > 1100.0f) {
            creditsScrollY_ = 0.0f;
        }
        return;
    }
    if (stateManager_.screen() == ScreenMode::MainMenu) {
        menuToastTimer_ = std::max(0.0f, menuToastTimer_ - dt);
        if (menuToastTimer_ <= 0.0f) menuToast_.clear();
        return;
    }
    if (stateManager_.screen() == ScreenMode::LevelComplete ||
        stateManager_.screen() == ScreenMode::CampaignComplete) {
        victoryClock_ += dt;
        return;
    }
    if (stateManager_.screen() != ScreenMode::Playing || stateManager_.isPlayerDead()) {
        return;
    }
    if (activeVivaQuestion_ >= 0) {
        dialogue_.update(dt);
        return;
    }
    if (hitStopTimer_ > 0.0f) {
        hitStopTimer_ = std::max(0.0f, hitStopTimer_ - dt);
        screenShakeTimer_ = std::max(0.0f, screenShakeTimer_ - dt);
        return;
    }
    animClock_ += dt;
    levelElapsedSec_ += dt;
    playerRecoil_ = std::max(0.0f, playerRecoil_ - 18.0f * dt);
    dialogue_.update(dt);
    atmosphere_.update(dt, camera_.viewWidth(), camera_.viewHeight());

    if (stateManager_.state() == GameState::TacticalPause) {
        if (activeInteractableIndex_ >= 0 &&
            activeInteractableIndex_ < static_cast<int>(interactables_.size())) {
            auto& item = interactables_[static_cast<size_t>(activeInteractableIndex_)];
            if (item.puzzle) {
                item.puzzle->update(dt);
                const PuzzleStatus st = item.puzzle->status();
                if (st == PuzzleStatus::Won) {
                    assets_.playSfx("puzzle_win");
                    item.solved = true;
                    if (item.def.kind == InteractableKind::Door) {
                        tileMap_.setTileAt(item.def.tileX, item.def.tileY, 0);
                    } else if (item.def.kind == InteractableKind::Terminal) {
                        for (auto& g : guards_) {
                            if (g.archetype() == GuardArchetype::Boss) {
                                g.setShielded(false);
                                dialogue_.trigger("kaelen", "shield_down", assets_);
                            }
                        }
                        for (auto& cam : cameras_) cam.disabled = true;
                        for (auto& las : lasers_) las.disabled = true;
                    }
                    dialogue_.trigger("vex", "hack", assets_);
                    item.puzzle.reset();
                    activeInteractableIndex_ = -1;
                    stateManager_.setState(GameState::Explore);
                } else if (st == PuzzleStatus::Lost || st == PuzzleStatus::TimedOut) {
                    assets_.playSfx("alarm");
                    const Vec2 playerCenter{playerRect_.x + playerRect_.w * 0.5f,
                                            playerRect_.y + playerRect_.h * 0.5f};
                    for (auto& g : guards_) {
                        g.forceCombat(playerCenter);
                    }
                    item.puzzle.reset();
                    activeInteractableIndex_ = -1;
                    stateManager_.setState(GameState::Combat);
                    wasInCombat_ = true;
                }
            }
        }
        return;
    }

    if (stateManager_.state() == GameState::UpgradePuzzle) {
        if (activeUpgradeIndex_ >= 0 &&
            activeUpgradeIndex_ < static_cast<int>(upgradeStations_.size())) {
            auto& st = upgradeStations_[static_cast<size_t>(activeUpgradeIndex_)];
            if (st.puzzle) {
                st.puzzle->update(dt);
                const PuzzleStatus status = st.puzzle->status();
                if (status != PuzzleStatus::InProgress) {
                    if (!st.puzzle->questionId().empty()) {
                        saveData_.usedQuestionIds.insert(st.puzzle->questionId());
                    }
                    if (status == PuzzleStatus::Won) {
                        assets_.playSfx("puzzle_win");
                        st.unlocked = true;
                        saveData_.unlockedUpgrades.insert(st.def.upgradeKey);
                        combat_.applyUpgrade(st.def.upgradeKey);
                    } else {
                        assets_.playSfx("puzzle_lose");
                    }
                    SaveManager::save(savePath_, saveData_);
                    hasSaveFile_ = true;
                    st.puzzle.reset();
                    activeUpgradeIndex_ = -1;
                    stateManager_.setState(GameState::Explore);
                }
            }
        }
        return;
    }

    screenShakeTimer_ = std::max(0.0f, screenShakeTimer_ - dt);
    gunshotSoundTimer_ = std::max(0.0f, gunshotSoundTimer_ - dt);

    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    float moveX = 0.0f;
    float moveY = 0.0f;

    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) moveY -= 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) moveY += 1.0f;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) moveX -= 1.0f;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) moveX += 1.0f;

    const bool isSneaking = (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]);
    const bool isSprinting = !isSneaking && (keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL]);
    const float speedMult = isSneaking ? 0.55f : (isSprinting ? 1.40f : 1.0f);

    if (moveX != 0.0f || moveY != 0.0f) {
        hasClickTarget_ = false;
        clickPath_.clear();
    } else if (hasClickTarget_ && !clickPath_.empty()) {
        const Vec2 pcNow{playerRect_.x + playerRect_.w * 0.5f, playerRect_.y + playerRect_.h * 0.5f};
        const Vec2 wp = clickPath_.front();
        const float dx = wp.x - pcNow.x;
        const float dy = wp.y - pcNow.y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= 12.0f) {
            clickPath_.erase(clickPath_.begin());
            if (clickPath_.empty()) {
                hasClickTarget_ = false;
            }
        } else {
            moveX = dx / dist;
            moveY = dy / dist;
        }
    }

    const bool isMoving = (moveX != 0.0f || moveY != 0.0f);
    if (moveX != 0.0f && moveY != 0.0f) {
        constexpr float invSqrt2 = 0.70710678f;
        moveX *= invSqrt2;
        moveY *= invSqrt2;
    }

    // Smooth acceleration & friction
    const float targetVx = moveX * playerSpeed_ * speedMult;
    const float targetVy = moveY * playerSpeed_ * speedMult;
    const float accelRate = isMoving ? 14.0f : 18.0f;
    const float blend = std::min(1.0f, accelRate * dt);
    playerVel_.x += (targetVx - playerVel_.x) * blend;
    playerVel_.y += (targetVy - playerVel_.y) * blend;

    const NS_TileGrid grid = tileMap_.gridView();
    playerRect_ = ns_move_with_wall_slide(&grid, playerRect_, playerVel_.x * dt, playerVel_.y * dt);

    const Vec2 playerCenter{playerRect_.x + playerRect_.w * 0.5f,
                            playerRect_.y + playerRect_.h * 0.5f};

    const int ptx = static_cast<int>(std::floor(playerCenter.x / static_cast<float>(tileMap_.tileSize())));
    const int pty = static_cast<int>(std::floor(playerCenter.y / static_cast<float>(tileMap_.tileSize())));
    playerInShadow_ = (tileMap_.tileAt(ptx, pty) == 2);
    if (!playerInShadow_) {
        const float bushR = static_cast<float>(tileMap_.tileSize()) * 0.60f;
        for (const auto& bush : tileMap_.bushDefs()) {
            const float bx = (bush.tileX + 0.5f) * static_cast<float>(tileMap_.tileSize());
            const float by = (bush.tileY + 0.5f) * static_cast<float>(tileMap_.tileSize());
            if ((playerCenter.x - bx) * (playerCenter.x - bx) +
                (playerCenter.y - by) * (playerCenter.y - by) <= bushR * bushR) {
                playerInShadow_ = true;
                break;
            }
        }
    }

    // Hunter Assassin feel: automatic fast knife takedown when moving close behind/beside an unaware guard
    if (stateManager_.state() == GameState::Explore && findTakedownTarget() >= 0) {
        tryTakedown();
    }

    int mouseX = 0;
    int mouseY = 0;
    const Uint32 mouseButtons = SDL_GetMouseState(&mouseX, &mouseY);
    const float zoom = camera_.zoom();
    const float aimX = (static_cast<float>(mouseX) / zoom + camera_.x()) - playerCenter.x;
    const float aimY = (static_cast<float>(mouseY) / zoom + camera_.y()) - playerCenter.y;
    const float aimLen = std::sqrt(aimX * aimX + aimY * aimY);
    if (aimLen > 1e-4f) {
        aimDir_ = Vec2{aimX / aimLen, aimY / aimLen};
    }

    if ((mouseButtons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0) {
        if (combat_.tryPlayerFire(playerCenter, aimDir_)) {
            assets_.playSfx("shoot");
            playerRecoil_ = 4.5f;
            atmosphere_.addShellCasing(playerCenter.x, playerCenter.y, aimDir_.x, aimDir_.y);
            particles_.spawnBurst(playerCenter.x + aimDir_.x * 18.0f,
                                  playerCenter.y + aimDir_.y * 18.0f,
                                  5, 160.0f, 0.14f, 3, SDL_Color{255, 235, 130, 255});
            gunshotSoundTimer_ = 0.25f;
            screenShakeTimer_ = std::max(screenShakeTimer_, 0.05f);
            screenShakeIntensity_ = std::max(screenShakeIntensity_, 2.0f);
        }
    }

    if (isMoving) {
        const float speedRatio = std::sqrt(playerVel_.x * playerVel_.x + playerVel_.y * playerVel_.y) / std::max(1.0f, playerSpeed_);
        playerStridePhase_ += dt * (5.0f + speedRatio * 9.0f);
        footprintTimer_ -= dt;
        if (footprintTimer_ <= 0.0f) {
            const float side = (std::sin(playerStridePhase_) >= 0.0f) ? 4.0f : -4.0f;
            atmosphere_.addFootprint(playerCenter.x - aimDir_.y * side, playerCenter.y + aimDir_.x * side);
            const int gid = tileMap_.groundTileAt(ptx, pty);
            if (gid >= 1 && gid <= 4) {
                assets_.playSfx("footstep_grass");
            } else if (gid >= 42 && gid <= 47) {
                assets_.playSfx("footstep_wood");
            } else {
                assets_.playSfx("footstep_stone");
            }
            footprintTimer_ = isSneaking ? 0.36f : 0.24f;
        }
    }
    takedownAnimTimer_ = std::max(0.0f, takedownAnimTimer_ - dt);
    const float targetAimRad = std::atan2(aimDir_.y, aimDir_.x);
    playerVisualAngleRad_ = rotateAngleSmooth(playerVisualAngleRad_, targetAimRad, dt * 14.0f);

    for (auto& fb : fallenBodies_) {
        fb.life -= dt;
    }
    fallenBodies_.erase(
        std::remove_if(fallenBodies_.begin(), fallenBodies_.end(), [](const FallenBody& b) { return b.life <= 0.0f; }),
        fallenBodies_.end());

    struct GuardSnap { Vec2 pos; float ang; GuardArchetype arch; bool wasAlive; };
    std::vector<GuardSnap> preCombatSnaps;
    preCombatSnaps.reserve(guards_.size());
    for (const auto& g : guards_) {
        preCombatSnaps.push_back(GuardSnap{g.center(), g.facingRad(), g.archetype(), g.isAlive()});
    }

    const float moveNoise = isMoving ? (isSneaking ? 35.0f : (isSprinting ? 260.0f : 155.0f)) : 0.0f;
    const float shotNoise = (gunshotSoundTimer_ > 0.0f) ? combat_.currentWeaponNoiseRadius() : 0.0f;
    playerSoundRadius_ = std::max(moveNoise, shotNoise);

    const CombatStepEvents events = combat_.update(
        dt, grid, playerRect_, playerCenter, guards_, stateManager_.state() == GameState::Combat, &props_);

    if (events.guardKilled) {
        for (const auto& snap : preCombatSnaps) {
            if (!snap.wasAlive) continue;
            bool stillPresent = false;
            for (const auto& g : guards_) {
                const Vec2 gc = g.center();
                if ((gc.x - snap.pos.x) * (gc.x - snap.pos.x) + (gc.y - snap.pos.y) * (gc.y - snap.pos.y) < 400.0f) {
                    stillPresent = true;
                    break;
                }
            }
            if (!stillPresent) {
                saveData_.coins += 10;
                fallenBodies_.push_back(FallenBody{snap.pos.x, snap.pos.y, snap.ang + 1.57f, 10.0f, snap.arch});
            }
        }
    }

    if (events.explosionTriggered) {
        assets_.playPositionalSfx("explosion", events.explosionPos.x - playerCenter.x,
                                  events.explosionPos.y - playerCenter.y);
        particles_.spawnBurst(events.explosionPos.x, events.explosionPos.y,
                              24, 220.0f, 0.55f, 7, SDL_Color{255, 145, 50, 255});
        hitStopTimer_ = 0.055f;
        screenShakeTimer_ = 0.35f;
        screenShakeIntensity_ = 10.0f;
        dialogue_.trigger("vex", "explosion", assets_);
    }
    if (events.glassBroken) {
        assets_.playPositionalSfx("glass", events.glassPos.x - playerCenter.x,
                                  events.glassPos.y - playerCenter.y);
        particles_.spawnBurst(events.glassPos.x, events.glassPos.y,
                              12, 140.0f, 0.35f, 3, SDL_Color{185, 240, 255, 230});
        dialogue_.trigger("guard", "glass", assets_);
    }

    if (events.decoyLanded) {
        assets_.playSfx("pickup");
        particles_.spawnBurst(events.decoyNoisePos.x, events.decoyNoisePos.y,
                              10, 90.0f, 0.35f, 3, SDL_Color{110, 225, 255, 255});
    }

    bool anyCombat = false;
    for (auto& guard : guards_) {
        guard.update(dt, grid, playerCenter, playerSoundRadius_, playerInShadow_,
                     events.decoyNoisePos, events.decoyNoiseRadius);
        if (guard.alertState() == AlertState::Combat) {
            anyCombat = true;
        }
    }

    if (anyCombat && !wasInCombat_) {
        assets_.playSfx("alarm");
        ++levelDetections_;
        assets_.setMusicVolume(std::min(100, saveData_.musicVolume + 20));
        dialogue_.trigger("guard", "combat", assets_);
    } else if (!anyCombat && wasInCombat_) {
        assets_.setMusicVolume(saveData_.musicVolume);
    }
    wasInCombat_ = anyCombat;

    if (!anyCombat && !guards_.empty()) {
        ambientBarkTimer_ -= dt;
        if (ambientBarkTimer_ <= 0.0f) {
            ambientBarkTimer_ = 10.0f;
            if (!dialogue_.isActive()) {
                dialogue_.trigger("guard", "idle", assets_);
            }
        }
    }

    // Security Cameras & Laser Grids
    const float ts = static_cast<float>(tileMap_.tileSize());
    for (auto& cam : cameras_) {
        if (cam.disabled) continue;
        cam.phase += dt * cam.def.sweepSpeed;
        const float baseRad = cam.def.baseAngleDeg * (3.14159265f / 180.0f);
        const float halfSweep = (cam.def.sweepDeg * 0.5f) * (3.14159265f / 180.0f);
        cam.currentAngleRad = baseRad + std::sin(cam.phase) * halfSweep;

        const float cx = (static_cast<float>(cam.def.tileX) + 0.5f) * ts;
        const float cy = (static_cast<float>(cam.def.tileY) + 0.5f) * ts;
        const float halfFov = (cam.def.fovDeg * 0.5f) * (3.14159265f / 180.0f);
        const float effRange = playerInShadow_ ? (cam.def.range * 0.55f) : cam.def.range;
        if (ns_is_in_vision_cone(&grid, cx, cy, cam.currentAngleRad, halfFov, effRange,
                                 playerCenter.x, playerCenter.y) != 0) {
            for (auto& g : guards_) g.forceCombat(playerCenter);
            if (!wasInCombat_) assets_.playSfx("alarm");
            anyCombat = true;
            wasInCombat_ = true;
        }
    }

    laserDamageCooldown_ = std::max(0.0f, laserDamageCooldown_ - dt);
    for (auto& l : lasers_) {
        if (l.disabled) {
            l.active = false;
            continue;
        }
        l.timer += dt;
        l.active = (std::fmod(l.timer, l.def.period) < l.def.onDuration);
        if (l.active && laserDamageCooldown_ <= 0.0f &&
            ptx == l.def.tileX && pty == l.def.tileY) {
            laserDamageCooldown_ = 0.75f;
            for (auto& g : guards_) g.forceCombat(playerCenter);
            assets_.playSfx("alarm");
            anyCombat = true;
            wasInCombat_ = true;
            particles_.spawnBurst(playerCenter.x, playerCenter.y, 10, 140.0f, 0.25f, 4,
                                  SDL_Color{255, 70, 70, 255});
            screenShakeTimer_ = 0.16f;
            screenShakeIntensity_ = 6.0f;
        }
    }

    stateManager_.setState(anyCombat ? GameState::Combat : GameState::Explore);

    if (events.pickupCollected) {
        assets_.playSfx("pickup");
    }
    if (events.playerHit) {
        assets_.playSfx("hit");
        playerVel_.x += events.lastPlayerKnockback.x;
        playerVel_.y += events.lastPlayerKnockback.y;
        particles_.spawnBurst(events.lastHitPos.x, events.lastHitPos.y,
                              8, 130.0f, 0.22f, 3, SDL_Color{255, 95, 95, 255});
        screenShakeTimer_ = 0.16f;
        screenShakeIntensity_ = 6.0f;
    } else if (events.guardHit) {
        assets_.playPositionalSfx("impact_soft", events.lastHitPos.x - playerCenter.x,
                                  events.lastHitPos.y - playerCenter.y);
        particles_.spawnBurst(events.lastHitPos.x, events.lastHitPos.y,
                              7, 120.0f, 0.20f, 4, SDL_Color{255, 215, 110, 255});
        if (events.guardKilled) {
            hitStopTimer_ = 0.04f;
        }
        screenShakeTimer_ = std::max(screenShakeTimer_, 0.07f);
        screenShakeIntensity_ = std::max(screenShakeIntensity_, 2.5f);
    }

    // Collectibles (coins & gems)
    for (auto& col : collectibles_) {
        if (col.collected) continue;
        const float dx = playerCenter.x - col.x;
        const float dy = playerCenter.y - col.y;
        if (dx * dx + dy * dy <= 24.0f * 24.0f) {
            col.collected = true;
            saveData_.coins += col.value;
            assets_.playSfx("pickup");
            particles_.spawnBurst(col.x, col.y, 10, 120.0f, 0.28f, 3,
                                  col.isGem ? SDL_Color{120, 245, 255, 255} : SDL_Color{255, 215, 70, 255});
        }
    }

    // Landmines
    for (auto& m : mines_) {
        if (m.triggered) continue;
        const float mx = (static_cast<float>(m.tileX) + 0.5f) * ts;
        const float my = (static_cast<float>(m.tileY) + 0.5f) * ts;
        bool detonate = ((playerCenter.x - mx) * (playerCenter.x - mx) +
                         (playerCenter.y - my) * (playerCenter.y - my) <= 22.0f * 22.0f);
        if (!detonate) {
            for (const auto& proj : combat_.projectiles()) {
                if ((proj.pos.x - mx) * (proj.pos.x - mx) +
                    (proj.pos.y - my) * (proj.pos.y - my) <= 18.0f * 18.0f) {
                    detonate = true;
                    break;
                }
            }
        }
        if (detonate) {
            m.triggered = true;
            assets_.playSfx("explosion");
            particles_.spawnBurst(mx, my, 26, 230.0f, 0.55f, 6, SDL_Color{255, 130, 45, 255});
            screenShakeTimer_ = 0.35f;
            screenShakeIntensity_ = 9.0f;
            if ((playerCenter.x - mx) * (playerCenter.x - mx) +
                (playerCenter.y - my) * (playerCenter.y - my) <= 72.0f * 72.0f) {
                combat_.damagePlayer(45);
            }
            for (auto& g : guards_) {
                const Vec2 gc = g.center();
                if ((gc.x - mx) * (gc.x - mx) + (gc.y - my) * (gc.y - my) <= 95.0f * 95.0f) {
                    g.takeDamage(90);
                } else {
                    g.forceCombat(Vec2{mx, my});
                }
            }
        }
    }

    particles_.update(dt);

    if (!combat_.player().isAlive()) {
        stateManager_.setPlayerDead(true);
        return;
    }

    // Secret spots (Hidden Rooms, NIET Signboard, AIML Lab, Canteen, Posters)
    for (const auto& spot : tileMap_.secretSpotDefs()) {
        const float sx = (static_cast<float>(spot.tileX) + 0.5f) * ts;
        const float sy = (static_cast<float>(spot.tileY) + 0.5f) * ts;
        const float dx = playerCenter.x - sx;
        const float dy = playerCenter.y - sy;
        if (dx * dx + dy * dy <= (ts * 0.95f) * (ts * 0.95f)) {
            if (EasterEggTracker::discover(spot.secretId, saveData_)) {
                assets_.playSfx("puzzle_win");
                SaveManager::save(savePath_, saveData_);
                particles_.spawnBurst(sx, sy, 16, 130.0f, 0.45f, 4, SDL_Color{255, 225, 95, 255});
                dialogue_.showCustom(spot.speaker, spot.message, 5.0f);
                if (spot.isHeal) {
                    combat_.healPlayer(25);
                }
            }
        }
    }

    // Team-named guard proximity banter
    for (const auto& g : guards_) {
        const Vec2 gc = g.center();
        const float dx = playerCenter.x - gc.x;
        const float dy = playerCenter.y - gc.y;
        if (dx * dx + dy * dy <= 115.0f * 115.0f) {
            std::string bId;
            std::string bMsg;
            if (g.guardName() == "Officer Ram") {
                bId = "banter_ram";
                bMsg = "OFFICER RAM: DID YOU PUSH TO V2 BEFORE THE DEMO?";
            } else if (g.guardName() == "Guard Nidhish") {
                bId = "banter_nidhish";
                bMsg = "GUARD NIDHISH: MY FLASHLIGHT CONE IS CLIPPING CLEANLY!";
            } else if (g.guardName() == "Guard Nishant") {
                bId = "banter_nishant";
                bMsg = "GUARD NISHANT: MY A* PATH SAYS COFFEE IS 3 TILES AWAY.";
            } else if (g.guardName() == "Officer Praveen") {
                bId = "banter_praveen";
                bMsg = "OFFICER PRAVEEN: 75% ATTENDANCE? BETTER SPRINT TO LECTURE!";
            }
            if (!bId.empty() && EasterEggTracker::discover(bId, saveData_)) {
                SaveManager::save(savePath_, saveData_);
                assets_.playSfx("radio_blip");
                dialogue_.showCustom("guard", bMsg, 4.5f);
            }
        }
    }

    // Check extraction when all objectives are complete
    if (allObjectivesComplete()) {
        const float ex = (static_cast<float>(tileMap_.extractionTileX()) + 0.5f) * ts;
        const float ey = (static_cast<float>(tileMap_.extractionTileY()) + 0.5f) * ts;
        const float edx = playerCenter.x - ex;
        const float edy = playerCenter.y - ey;
        if (edx * edx + edy * edy <= (ts * 0.65f) * (ts * 0.65f)) {
            if (specialLevelMode_ == 6) {
                EasterEggTracker::discover("viva_boss_clear", saveData_);
                saveData_.coins += 100;
                SaveManager::save(savePath_, saveData_);
                lastEarnedStars_ = 3;
                victoryClock_ = 0.0f;
                stateManager_.setScreen(ScreenMode::CampaignComplete);
                return;
            }
            if (specialLevelMode_ == 7) {
                SaveManager::save(savePath_, saveData_);
                stateManager_.setScreen(ScreenMode::MainMenu);
                menuSelection_ = 0;
                return;
            }
            if (levelDetections_ == 0) {
                saveData_.achievements.insert("GHOST_OPERATIVE");
            }
            const int stars = (levelDetections_ == 0 && levelElapsedSec_ < 110.0f) ? 3
                              : (levelDetections_ <= 1)                           ? 2
                                                                                  : 1;
            lastEarnedStars_ = stars;
            victoryClock_ = 0.0f;
            const size_t lvlIdx = static_cast<size_t>(std::clamp(currentLevel_ - 1, 0, 4));
            saveData_.levelStars[lvlIdx] = std::max(saveData_.levelStars[lvlIdx], stars);
            saveData_.coins += stars * 20;
            if (currentLevel_ < maxLevels_) {
                saveData_.currentLevel = currentLevel_ + 1;
                SaveManager::save(savePath_, saveData_);
                hasSaveFile_ = true;
                stateManager_.setScreen(ScreenMode::LevelComplete);
            } else {
                saveData_.achievements.insert("CAMPAIGN_HERO");
                SaveManager::save(savePath_, saveData_);
                hasSaveFile_ = true;
                stateManager_.setScreen(ScreenMode::CampaignComplete);
            }
            return;
        }
    }

    const int worldW = tileMap_.width() * tileMap_.tileSize();
    const int worldH = tileMap_.height() * tileMap_.tileSize();
    if (isMoving || (mouseButtons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0) {
        introFlyTimer_ = 0.0f;
    }
    if (introFlyTimer_ > 0.0f) {
        introFlyTimer_ = std::max(0.0f, introFlyTimer_ - dt);
        camera_.followSmoothLookAhead(playerCenter.x, playerCenter.y, 0.0f, 0.0f, worldW, worldH, dt, 2.8f);
    } else {
        camera_.followSmoothLookAhead(playerCenter.x, playerCenter.y,
                                      aimDir_.x * 38.0f, aimDir_.y * 38.0f,
                                      worldW, worldH, dt, 10.0f);
    }
}

void Game::render() {
    renderFrame();
    SDL_RenderPresent(renderer_.get());
}

void Game::renderFrame() {
    if (stateManager_.screen() == ScreenMode::Splash) {
        MenuRenderer::renderSplash(renderer_.get(), camera_.viewWidth(), camera_.viewHeight(), splashClock_);
        return;
    }
    if (stateManager_.screen() == ScreenMode::Credits) {
        MenuRenderer::renderCredits(renderer_.get(), camera_.viewWidth(), camera_.viewHeight(),
                                    creditsScrollY_, EasterEggTracker::foundCount(saveData_),
                                    EasterEggTracker::totalSecrets());
        return;
    }
    if (stateManager_.screen() == ScreenMode::MainMenu) {
        int totalStars = 0;
        for (int s : saveData_.levelStars) totalStars += s;
        MenuRenderer::renderMainMenu(
            renderer_.get(), camera_.viewWidth(), camera_.viewHeight(), menuSelection_, hasSaveFile_,
            saveSlot_, saveData_.difficulty, saveData_.coins, saveData_.equippedSkin,
            saveData_.equippedKnife, totalStars, EasterEggTracker::foundCount(saveData_),
            EasterEggTracker::totalSecrets(), EasterEggTracker::isDevRoomUnlocked(saveData_),
            menuToast_);
        return;
    }
    if (stateManager_.screen() == ScreenMode::Briefing) {
        MenuRenderer::renderBriefing(
            renderer_.get(), camera_.viewWidth(), camera_.viewHeight(),
            tileMap_.name(), tileMap_.briefingText());
        return;
    }

    SDL_SetRenderDrawColor(renderer_.get(), 18, 22, 28, 255);
    SDL_RenderClear(renderer_.get());

    float shakeX = 0.0f;
    float shakeY = 0.0f;
    const bool worldFrozen = (stateManager_.state() == GameState::TacticalPause ||
                              stateManager_.state() == GameState::UpgradePuzzle ||
                              stateManager_.screen() != ScreenMode::Playing);
    if (screenShakeTimer_ > 0.0f && !worldFrozen) {
        const float phase = screenShakeTimer_ * 90.0f;
        shakeX = std::sin(phase) * screenShakeIntensity_;
        shakeY = std::cos(phase * 1.3f) * screenShakeIntensity_;
    }

    const int ts = tileMap_.tileSize();
    const float zoom = camera_.zoom();
    const float camX = camera_.x() + shakeX;
    const float camY = camera_.y() + shakeY;
    const float viewWorldW = static_cast<float>(camera_.viewWidth()) / zoom;
    const float viewWorldH = static_cast<float>(camera_.viewHeight()) / zoom;

    const int startTx = std::max(0, static_cast<int>(std::floor(camX / static_cast<float>(ts))));
    const int endTx = std::min(tileMap_.width() - 1,
                               static_cast<int>(std::floor((camX + viewWorldW) / static_cast<float>(ts))));
    const int startTy = std::max(0, static_cast<int>(std::floor(camY / static_cast<float>(ts))));
    const int endTy = std::min(tileMap_.height() - 1,
                               static_cast<int>(std::floor((camY + viewWorldH) / static_cast<float>(ts))));

    SDL_Texture* wallTex = assets_.texture("wall");
    SDL_Texture* shadowTex = assets_.texture("soft_shadow");
    SDL_Texture* softLightTex = assets_.texture("soft_light");

    auto tileTexById = [&](int id) -> SDL_Texture* {
        if (id <= 0) return nullptr;
        char buf[16];
        std::snprintf(buf, sizeof(buf), "tile_%02d", id);
        return assets_.texture(buf);
    };

    // LAYER 1: Ground (grass, soil, stone, sand, water, wood)
    for (int ty = startTy; ty <= endTy; ++ty) {
        for (int tx = startTx; tx <= endTx; ++tx) {
            const SDL_Rect tileRect = worldToScreenRect(
                static_cast<float>(tx * ts), static_cast<float>(ty * ts),
                static_cast<float>(ts), static_cast<float>(ts), camX, camY, zoom);
            const int gid = tileMap_.groundTileAt(tx, ty);
            SDL_Texture* gTex = tileTexById(gid);
            if (gTex != nullptr) {
                SDL_RenderCopy(renderer_.get(), gTex, nullptr, &tileRect);
            }
            if (tileMap_.tileAt(tx, ty) == 2) {
                SDL_SetRenderDrawColor(renderer_.get(), 8, 12, 24, 130);
                SDL_RenderFillRect(renderer_.get(), &tileRect);
            }
        }
    }

    // LAYER 2: Ground details (footprints, casings, critters, fallen bodies + stains, extraction pad)
    atmosphere_.renderWorld(renderer_.get(), camX, camY, zoom);
    for (const auto& fb : fallenBodies_) {
        const float fade = std::clamp(fb.life / 3.0f, 0.0f, 1.0f);
        if (shadowTex != nullptr) {
            SDL_SetTextureColorMod(shadowTex, 150, 18, 28);
            SDL_SetTextureAlphaMod(shadowTex, static_cast<Uint8>(fade * 190.0f));
            const SDL_Rect stain = worldToScreenRect(fb.x - 18.0f, fb.y - 14.0f, 36.0f, 28.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), shadowTex, nullptr, &stain);
            SDL_SetTextureColorMod(shadowTex, 255, 255, 255);
            SDL_SetTextureAlphaMod(shadowTex, 255);
        }
        SDL_Texture* fTex = assets_.texture(guardTextureKey(fb.archetype));
        SDL_SetTextureColorMod(fTex, 130, 120, 125);
        SDL_SetTextureAlphaMod(fTex, static_cast<Uint8>(fade * 210.0f));
        const SDL_Rect fr = worldToScreenRect(fb.x - 20.0f, fb.y - 20.0f, 40.0f, 40.0f, camX, camY, zoom);
        SDL_RenderCopyEx(renderer_.get(), fTex, nullptr, &fr,
                         static_cast<double>(fb.angleRad) * (180.0 / 3.141592653589793), nullptr, SDL_FLIP_NONE);
        SDL_SetTextureAlphaMod(fTex, 255);
        SDL_SetTextureColorMod(fTex, 255, 255, 255);
    }
    renderExtraction(camX, camY, zoom);

    // LAYER 3: Drop shadows under walls, props, pickups, guards, player
    for (int ty = startTy; ty <= endTy; ++ty) {
        for (int tx = startTx; tx <= endTx; ++tx) {
            if (tileMap_.tileAt(tx, ty) == 1) {
                drawSoftShadow(renderer_.get(), shadowTex,
                               static_cast<float>(tx * ts), static_cast<float>(ty * ts),
                               static_cast<float>(ts), static_cast<float>(ts), camX, camY, zoom, 135);
            }
        }
    }
    for (const auto& prop : props_) {
        if (!prop.destroyed) {
            drawSoftShadow(renderer_.get(), shadowTex,
                           prop.rect.x, prop.rect.y, prop.rect.w, prop.rect.h, camX, camY, zoom, 140);
        }
    }
    for (const auto& p : combat_.pickups()) {
        if (p.active) {
            drawSoftShadow(renderer_.get(), shadowTex,
                           p.rect.x, p.rect.y, p.rect.w, p.rect.h, camX, camY, zoom, 110);
        }
    }
    for (const auto& rock : tileMap_.rockDefs()) {
        const float sz = static_cast<float>(ts) * rock.scale;
        drawSoftShadow(renderer_.get(), shadowTex,
                       rock.tileX * static_cast<float>(ts), rock.tileY * static_cast<float>(ts),
                       sz, sz, camX, camY, zoom, 130);
    }
    for (const auto& bush : tileMap_.bushDefs()) {
        const float sz = static_cast<float>(ts) * bush.scale;
        drawSoftShadow(renderer_.get(), shadowTex,
                       bush.tileX * static_cast<float>(ts), bush.tileY * static_cast<float>(ts),
                       sz, sz, camX, camY, zoom, 120);
    }
    for (const auto& tree : tileMap_.treeDefs()) {
        const float sz = static_cast<float>(ts) * tree.scale;
        const float cx = (tree.tileX + 0.5f) * static_cast<float>(ts);
        const float cy = (tree.tileY + 0.5f) * static_cast<float>(ts);
        drawSoftShadow(renderer_.get(), shadowTex,
                       cx - sz * 0.45f, cy - sz * 0.45f, sz * 0.9f, sz * 0.9f, camX, camY, zoom, 145);
    }
    for (const auto& guard : guards_) {
        const NS_RectF gr = guard.rect();
        drawSoftShadow(renderer_.get(), shadowTex, gr.x, gr.y, gr.w, gr.h, camX, camY, zoom, 170);
    }
    drawSoftShadow(renderer_.get(), shadowTex,
                   playerRect_.x, playerRect_.y, playerRect_.w, playerRect_.h, camX, camY, zoom, 175);

    // LAYER 4: Walls, Rocks, Bushes & Props
    for (int ty = startTy; ty <= endTy; ++ty) {
        for (int tx = startTx; tx <= endTx; ++tx) {
            const int wid = tileMap_.wallTileAt(tx, ty);
            if (tileMap_.tileAt(tx, ty) == 1 && wid >= 0) {
                // If ground is water (19/20) and wid == 0, don't cover water with a solid wall block
                const int gid = tileMap_.groundTileAt(tx, ty);
                if (wid == 0 && (gid == 19 || gid == 20)) {
                    continue;
                }
                const SDL_Rect tileRect = worldToScreenRect(
                    static_cast<float>(tx * ts), static_cast<float>(ty * ts),
                    static_cast<float>(ts), static_cast<float>(ts), camX, camY, zoom);
                SDL_Texture* wTex = (wid > 0) ? tileTexById(wid) : wallTex;
                // Flip wall strip if adjacent walkable floor is on the opposite side for seamless corners
                SDL_RendererFlip flip = SDL_FLIP_NONE;
                if (wid == 500 && tx > 0 && tileMap_.tileAt(tx - 1, ty) != 1 && tileMap_.tileAt(tx + 1, ty) == 1) {
                    flip = SDL_FLIP_HORIZONTAL;
                } else if (wid == 520 && ty > 0 && tileMap_.tileAt(tx, ty - 1) != 1 && tileMap_.tileAt(tx, ty + 1) == 1) {
                    flip = SDL_FLIP_VERTICAL;
                }
                SDL_RenderCopyEx(renderer_.get(), wTex, nullptr, &tileRect, 0.0, nullptr, flip);
            }
        }
    }
    for (const auto& rock : tileMap_.rockDefs()) {
        const float sz = static_cast<float>(ts) * rock.scale;
        const SDL_Rect rr = worldToScreenRect(
            rock.tileX * static_cast<float>(ts), rock.tileY * static_cast<float>(ts),
            sz, sz, camX, camY, zoom);
        SDL_RenderCopy(renderer_.get(), tileTexById(rock.tileId), nullptr, &rr);
    }
    SDL_Texture* bushTex = assets_.texture("tile_235");
    for (const auto& bush : tileMap_.bushDefs()) {
        const float sz = static_cast<float>(ts) * bush.scale;
        const float cx = (bush.tileX + 0.5f) * static_cast<float>(ts);
        const float cy = (bush.tileY + 0.5f) * static_cast<float>(ts);
        const SDL_Rect br = worldToScreenRect(cx - sz * 0.5f, cy - sz * 0.5f, sz, sz, camX, camY, zoom);
        SDL_RenderCopy(renderer_.get(), bushTex, nullptr, &br);
    }
    renderPropsAndLamps(camX, camY, zoom);
    renderInteractables(camX, camY, zoom);
    renderHazards(camX, camY, zoom);

    for (const auto& p : combat_.pickups()) {
        if (!p.active) continue;
        const SDL_Rect pr = worldToScreenRect(p.rect.x, p.rect.y, p.rect.w, p.rect.h, camX, camY, zoom);
        SDL_Texture* tex = assets_.texture(p.type == PickupType::Health ? "pickup_hp" : "pickup_ammo");
        SDL_RenderCopy(renderer_.get(), tex, nullptr, &pr);
    }

    // Coins, Gems & Landmines
    for (const auto& col : collectibles_) {
        if (col.collected) continue;
        const float bob = std::sin(animClock_ * 5.0f + col.x * 0.05f) * 2.5f;
        const float sx = (col.x - camX) * zoom;
        const float sy = (col.y + bob - camY) * zoom;
        const float r = (col.isGem ? 9.0f : 7.0f) * zoom;
        const SDL_Color outer = col.isGem ? SDL_Color{90, 235, 255, 255} : SDL_Color{255, 205, 55, 255};
        const SDL_Color inner = col.isGem ? SDL_Color{225, 255, 255, 255} : SDL_Color{255, 245, 165, 255};
        const std::array<SDL_Vertex, 12> dVerts{
            SDL_Vertex{SDL_FPoint{sx, sy}, inner, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy - r}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx + r, sy}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy}, inner, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx + r, sy}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy + r}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy}, inner, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy + r}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx - r, sy}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy}, inner, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx - r, sy}, outer, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx, sy - r}, outer, {0.0f, 0.0f}}
        };
        SDL_RenderGeometry(renderer_.get(), nullptr, dVerts.data(), 12, nullptr, 0);
    }

    for (const auto& m : mines_) {
        if (m.triggered) continue;
        const float mx = (static_cast<float>(m.tileX) + 0.5f) * static_cast<float>(ts);
        const float my = (static_cast<float>(m.tileY) + 0.5f) * static_cast<float>(ts);
        if (softLightTex != nullptr) {
            const bool blink = (std::fmod(animClock_, 0.9f) < 0.45f);
            SDL_SetTextureColorMod(softLightTex, blink ? 255 : 140, 45, 45);
            SDL_SetTextureAlphaMod(softLightTex, blink ? 210 : 110);
            const SDL_Rect mr = worldToScreenRect(mx - 10.0f, my - 10.0f, 20.0f, 20.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), softLightTex, nullptr, &mr);
            SDL_SetTextureAlphaMod(softLightTex, 255);
        }
    }

    // Secret spots (subtle golden/cyan sparkle for undiscovered secrets)
    if (softLightTex != nullptr) {
        for (const auto& spot : tileMap_.secretSpotDefs()) {
            const bool found = (saveData_.foundSecrets.count(spot.secretId) > 0);
            const float sx = (static_cast<float>(spot.tileX) + 0.5f) * static_cast<float>(ts);
            const float sy = (static_cast<float>(spot.tileY) + 0.5f) * static_cast<float>(ts);
            const float pulse = 12.0f + 3.0f * std::sin(animClock_ * 4.0f + sx * 0.02f);
            SDL_SetTextureColorMod(softLightTex, found ? 110 : 255, found ? 235 : 215, found ? 175 : 85);
            SDL_SetTextureAlphaMod(softLightTex, found ? 110 : 210);
            const SDL_Rect sr = worldToScreenRect(sx - pulse, sy - pulse, pulse * 2.0f, pulse * 2.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), softLightTex, nullptr, &sr);
        }
        SDL_SetTextureAlphaMod(softLightTex, 255);
    }

    // Click-to-move A* path marker
    if (hasClickTarget_ && !clickPath_.empty() && softLightTex != nullptr) {
        SDL_SetTextureColorMod(softLightTex, 100, 235, 255);
        for (size_t i = 0; i < clickPath_.size(); ++i) {
            const float wx = clickPath_[i].x;
            const float wy = clickPath_[i].y;
            const float sz = (i + 1 == clickPath_.size()) ? 16.0f : 7.0f;
            SDL_SetTextureAlphaMod(softLightTex, (i + 1 == clickPath_.size()) ? 235 : 140);
            const SDL_Rect wr = worldToScreenRect(wx - sz, wy - sz, sz * 2.0f, sz * 2.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), softLightTex, nullptr, &wr);
        }
        SDL_SetTextureAlphaMod(softLightTex, 255);
    }

    // LAYER 5: Characters (Y-sorted) & Projectiles
    if (specialLevelMode_ == 7) {
        struct DevNpc { const char* name; const char* tex; int tx; int ty; };
        const DevNpc devs[4] = {
            {"RAM", "hitman_stand", 5, 4},
            {"NIDHISH", "soldier_stand", 9, 4},
            {"NISHANT", "survivor_gun", 5, 10},
            {"PRAVEEN", "manblue_gun", 9, 10}
        };
        for (const auto& d : devs) {
            const float dx = (static_cast<float>(d.tx) + 0.5f) * static_cast<float>(ts);
            const float dy = (static_cast<float>(d.ty) + 0.5f) * static_cast<float>(ts);
            drawSoftShadow(renderer_.get(), shadowTex, dx - 16.0f, dy - 16.0f, 32.0f, 32.0f, camX, camY, zoom, 155);
            const SDL_Rect dr = worldToScreenRect(dx - 22.0f, dy - 22.0f, 44.0f, 44.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), assets_.texture(d.tex), nullptr, &dr);
            BitmapFont::drawText(renderer_.get(), d.name, dr.x + 2, dr.y - 14, 1, SDL_Color{120, 255, 190, 255});
        }
    }
    struct CharDrawItem {
        float sortY = 0.0f;
        int guardIndex = -1;
    };
    std::vector<CharDrawItem> charOrder;
    charOrder.reserve(guards_.size() + 1);
    for (size_t i = 0; i < guards_.size(); ++i) {
        const NS_RectF gr = guards_[i].rect();
        charOrder.push_back(CharDrawItem{gr.y + gr.h, static_cast<int>(i)});
    }
    charOrder.push_back(CharDrawItem{playerRect_.y + playerRect_.h, -1});
    std::sort(charOrder.begin(), charOrder.end(),
              [](const CharDrawItem& a, const CharDrawItem& b) { return a.sortY < b.sortY; });

    const auto& pStats = combat_.player();
    const float walkSpeed = std::sqrt(playerVel_.x * playerVel_.x + playerVel_.y * playerVel_.y);
    const float pSpeedRatio = std::clamp(walkSpeed / std::max(1.0f, playerSpeed_), 0.0f, 1.3f);
    const float bobY = (walkSpeed > 20.0f) ? std::sin(playerStridePhase_ * 2.0f) * 2.2f : 0.0f;
    const float swayDeg = (walkSpeed > 20.0f) ? std::sin(playerStridePhase_) * 4.5f * pSpeedRatio : 0.0f;
    const float lungeFrac = (takedownAnimTimer_ > 0.0f) ? std::sin((takedownAnimTimer_ / 0.28f) * 3.14159265f) * 14.0f : 0.0f;
    const float recoilX = -aimDir_.x * playerRecoil_ + takedownLungeDir_.x * lungeFrac;
    const float recoilY = -aimDir_.y * playerRecoil_ + takedownLungeDir_.y * lungeFrac;

    for (const auto& item : charOrder) {
        if (item.guardIndex >= 0) {
            const size_t gi = static_cast<size_t>(item.guardIndex);
            const auto& guard = guards_[gi];
            const NS_RectF gr = guard.rect();
            const float gcx = gr.x + gr.w * 0.5f;
            const float gcy = gr.y + gr.h * 0.5f;

            // Striding legs under non-drone guards
            if (guard.archetype() != GuardArchetype::Drone) {
                const float gSpeed = (guard.alertState() == AlertState::Idle) ? 0.15f : 0.75f;
                drawStridingLegs(renderer_.get(), gcx, gcy, guard.facingRad(),
                                 animClock_ * 7.5f + static_cast<float>(gi) * 1.7f,
                                 gSpeed, camX, camY, zoom, SDL_Color{28, 36, 46, 255});
            }

            SDL_Texture* gTex = assets_.texture(guardTextureKey(guard.archetype()));
            const SDL_Color col = guard.hitFlashActive()
                                      ? SDL_Color{255, 255, 255, 255}
                                      : (guard.alertState() == AlertState::Combat
                                             ? SDL_Color{255, 195, 195, 255}
                                             : SDL_Color{235, 245, 240, 255});
            const float drawSz = std::max(gr.w, gr.h) * 1.45f * guardScaleFactor(guard.archetype());
            const SDL_Rect guardDraw = worldToScreenRect(
                gcx - drawSz * 0.5f, gcy - drawSz * 0.5f, drawSz, drawSz, camX, camY, zoom);
            SDL_SetTextureColorMod(gTex, col.r, col.g, col.b);
            const double angleDeg = static_cast<double>(guard.facingRad()) * (180.0 / 3.141592653589793);
            SDL_RenderCopyEx(renderer_.get(), gTex, nullptr, &guardDraw, angleDeg, nullptr, SDL_FLIP_NONE);
            SDL_SetTextureColorMod(gTex, 255, 255, 255);

            // Guard alert ? / ! and pair-chat ... indicators
            if (guard.alertState() == AlertState::Suspicious) {
                BitmapFont::drawText(renderer_.get(), "?", guardDraw.x + guardDraw.w / 2 - 4,
                                     guardDraw.y - 16, 2, SDL_Color{255, 225, 70, 255});
            } else if (guard.alertState() == AlertState::Alert || guard.alertState() == AlertState::Combat) {
                BitmapFont::drawText(renderer_.get(), "!", guardDraw.x + guardDraw.w / 2 - 4,
                                     guardDraw.y - 16, 2, SDL_Color{255, 75, 75, 255});
            } else {
                for (size_t oj = 0; oj < guards_.size(); ++oj) {
                    if (oj == gi) continue;
                    const Vec2 oc = guards_[oj].center();
                    if ((oc.x - gcx) * (oc.x - gcx) + (oc.y - gcy) * (oc.y - gcy) < 96.0f * 96.0f) {
                        BitmapFont::drawText(renderer_.get(), "...", guardDraw.x + guardDraw.w / 2 - 9,
                                             guardDraw.y - 12, 1, SDL_Color{200, 225, 245, 220});
                        break;
                    }
                }
            }

            if (guard.isShielded() && softLightTex != nullptr) {
                SDL_SetTextureColorMod(softLightTex, 75, 215, 255);
                SDL_SetTextureAlphaMod(softLightTex, 120);
                const SDL_Rect aura = worldToScreenRect(
                    gcx - drawSz * 0.8f, gcy - drawSz * 0.8f,
                    drawSz * 1.6f, drawSz * 1.6f, camX, camY, zoom);
                SDL_RenderCopy(renderer_.get(), softLightTex, nullptr, &aura);
                SDL_SetTextureAlphaMod(softLightTex, 255);
            }

            if (guard.health() < guard.maxHealth()) {
                const float hpRatio = static_cast<float>(guard.health()) / static_cast<float>(guard.maxHealth());
                SDL_Rect hpBg{guardDraw.x, guardDraw.y - 7, guardDraw.w, 4};
                SDL_SetRenderDrawColor(renderer_.get(), 20, 20, 20, 220);
                SDL_RenderFillRect(renderer_.get(), &hpBg);
                SDL_Rect hpFill{guardDraw.x, guardDraw.y - 7,
                                static_cast<int>(std::lround(static_cast<float>(guardDraw.w) * hpRatio)), 4};
                SDL_SetRenderDrawColor(renderer_.get(), 235, 70, 70, 255);
                SDL_RenderFillRect(renderer_.get(), &hpFill);
            }
        } else {
            const float pcx = playerRect_.x + playerRect_.w * 0.5f + recoilX;
            const float pcy = playerRect_.y + playerRect_.h * 0.5f + recoilY;
            drawStridingLegs(renderer_.get(), pcx, pcy, playerVisualAngleRad_,
                             playerStridePhase_, pSpeedRatio, camX, camY, zoom, SDL_Color{24, 28, 36, 255});

            const float pDrawSz = std::max(playerRect_.w, playerRect_.h) * 1.45f;
            const SDL_Rect playerDraw = worldToScreenRect(
                pcx - pDrawSz * 0.5f, pcy - pDrawSz * 0.5f + bobY, pDrawSz, pDrawSz, camX, camY, zoom);

            const char* pPoseKey = "hitman_silencer";
            if (takedownAnimTimer_ > 0.0f) {
                pPoseKey = "hitman_hold";
            } else if (pStats.ammo == 0) {
                pPoseKey = "hitman_reload";
            } else if (pStats.weapon == WeaponType::Rifle) {
                pPoseKey = "hitman_machine";
            } else if (pStats.weapon == WeaponType::Shotgun) {
                pPoseKey = "hitman_gun";
            }
            SDL_Texture* playerTex = assets_.texture(pPoseKey);
            if (pStats.hitFlashTimer > 0.0f) {
                SDL_SetTextureColorMod(playerTex, 255, 110, 110);
            } else if (saveData_.equippedSkin == 1) {
                SDL_SetTextureColorMod(playerTex, 165, 185, 215);
            } else if (saveData_.equippedSkin == 2) {
                SDL_SetTextureColorMod(playerTex, 220, 245, 255);
            } else {
                SDL_SetTextureColorMod(playerTex, 255, 255, 255);
            }
            const double aimDeg = static_cast<double>(playerVisualAngleRad_) * (180.0 / 3.141592653589793) +
                                  static_cast<double>(swayDeg);
            SDL_RenderCopyEx(renderer_.get(), playerTex, nullptr, &playerDraw, aimDeg, nullptr, SDL_FLIP_NONE);

            if (takedownAnimTimer_ > 0.0f) {
                const float progress = 1.0f - (takedownAnimTimer_ / 0.28f);
                const SDL_Color knifeCol = (saveData_.equippedKnife == 1) ? SDL_Color{195, 110, 255, 240}
                                           : (saveData_.equippedKnife == 2) ? SDL_Color{255, 85, 95, 240}
                                                                            : SDL_Color{165, 255, 235, 235};
                drawSlashArc(renderer_.get(), pcx, pcy,
                             std::atan2(takedownLungeDir_.y, takedownLungeDir_.x),
                             progress, camX, camY, zoom, knifeCol);
            }
        }
    }

    // Glowing tracer quads for projectiles
    for (const auto& proj : combat_.projectiles()) {
        const float len = std::sqrt(proj.vel.x * proj.vel.x + proj.vel.y * proj.vel.y);
        const float ux = (len > 1e-3f) ? (proj.vel.x / len) : 1.0f;
        const float uy = (len > 1e-3f) ? (proj.vel.y / len) : 0.0f;
        const float nx = -uy * 2.2f * zoom;
        const float ny = ux * 2.2f * zoom;
        const float sx = (proj.pos.x - camX) * zoom;
        const float sy = (proj.pos.y - camY) * zoom;
        const float tx = sx - ux * 14.0f * zoom;
        const float ty = sy - uy * 14.0f * zoom;
        const SDL_Color headCol = proj.fromPlayer ? SDL_Color{150, 248, 255, 255} : SDL_Color{255, 110, 80, 255};
        const SDL_Color tailCol{headCol.r, headCol.g, headCol.b, 0};
        const std::array<SDL_Vertex, 6> tVerts{
            SDL_Vertex{SDL_FPoint{sx + nx, sy + ny}, headCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx - nx, sy - ny}, headCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{tx, ty}, tailCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx + nx, sy + ny}, headCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{tx, ty}, tailCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{sx - nx, sy - ny}, headCol, {0.0f, 0.0f}}
        };
        SDL_RenderGeometry(renderer_.get(), nullptr, tVerts.data(), static_cast<int>(tVerts.size()), nullptr, 0);
    }

    const float px = (playerRect_.x + playerRect_.w * 0.5f - camX) * zoom;
    const float py = (playerRect_.y + playerRect_.h * 0.5f - camY) * zoom;

    if (pStats.muzzleFlashTimer > 0.0f && softLightTex != nullptr) {
        const float mx = playerRect_.x + playerRect_.w * 0.5f + pStats.muzzleDir.x * 22.0f;
        const float my = playerRect_.y + playerRect_.h * 0.5f + pStats.muzzleDir.y * 22.0f;
        SDL_SetTextureColorMod(softLightTex, 255, 235, 135);
        SDL_SetTextureAlphaMod(softLightTex, 235);
        const SDL_Rect fr = worldToScreenRect(mx - 18.0f, my - 18.0f, 36.0f, 36.0f, camX, camY, zoom);
        SDL_RenderCopy(renderer_.get(), softLightTex, nullptr, &fr);
        SDL_SetTextureAlphaMod(softLightTex, 255);
    }

    for (const auto& d : combat_.decoys()) {
        if (softLightTex != nullptr) {
            SDL_SetTextureColorMod(softLightTex, 110, 225, 255);
            SDL_SetTextureAlphaMod(softLightTex, 220);
            const float rad = d.landed ? (0.35f - d.pulseTimer) * 260.0f + 10.0f : 10.0f;
            const SDL_Rect dr = worldToScreenRect(d.pos.x - rad, d.pos.y - rad, rad * 2.0f, rad * 2.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), softLightTex, nullptr, &dr);
            SDL_SetTextureAlphaMod(softLightTex, 255);
        }
    }

    // LAYER 6: Roofs & Tree Canopies (fade when player is under them)
    SDL_Texture* canopyTex = assets_.texture("tile_183");
    const float playerWorldCx = playerRect_.x + playerRect_.w * 0.5f;
    const float playerWorldCy = playerRect_.y + playerRect_.h * 0.5f;
    for (const auto& tree : tileMap_.treeDefs()) {
        const float sz = static_cast<float>(ts) * tree.scale;
        const float cx = (tree.tileX + 0.5f) * static_cast<float>(ts);
        const float cy = (tree.tileY + 0.5f) * static_cast<float>(ts);
        const float dx = playerWorldCx - cx;
        const float dy = playerWorldCy - cy;
        const bool underCanopy = (dx * dx + dy * dy) <= (sz * 0.45f) * (sz * 0.45f);
        SDL_SetTextureAlphaMod(canopyTex, underCanopy ? 90 : 255);
        const SDL_Rect tr = worldToScreenRect(cx - sz * 0.5f, cy - sz * 0.5f, sz, sz, camX, camY, zoom);
        SDL_RenderCopyEx(renderer_.get(), canopyTex, nullptr, &tr, tree.rotDeg, nullptr, SDL_FLIP_NONE);
    }
    SDL_SetTextureAlphaMod(canopyTex, 255);

    // LAYER 7: Lighting (render-target night darkness + additive lights + soft raycasted cones)
    renderLightMap(camX, camY, zoom);
    for (const auto& rock : tileMap_.rockDefs()) {
        const float sz = static_cast<float>(ts) * rock.scale;
        drawSoftShadow(renderer_.get(), shadowTex,
                       rock.tileX * static_cast<float>(ts), rock.tileY * static_cast<float>(ts),
                       sz, sz, camX, camY, zoom, 130);
    }
    for (const auto& bush : tileMap_.bushDefs()) {
        const float sz = static_cast<float>(ts) * bush.scale;
        drawSoftShadow(renderer_.get(), shadowTex,
                       bush.tileX * static_cast<float>(ts), bush.tileY * static_cast<float>(ts),
                       sz, sz, camX, camY, zoom, 120);
    }
    for (const auto& tree : tileMap_.treeDefs()) {
        const float sz = static_cast<float>(ts) * tree.scale;
        const float cx = (tree.tileX + 0.5f) * static_cast<float>(ts);
        const float cy = (tree.tileY + 0.5f) * static_cast<float>(ts);
        drawSoftShadow(renderer_.get(), shadowTex,
                       cx - sz * 0.45f, cy - sz * 0.45f, sz * 0.9f, sz * 0.9f, camX, camY, zoom, 145);
    }
    for (const auto& guard : guards_) {
        renderVisionCone(guard, camX, camY, zoom);
    }

    // LAYER 8: Particles & Weather
    particles_.render(renderer_.get(), camX, camY, zoom, assets_.texture("smoke_puff"));
    atmosphere_.renderScreenWeather(renderer_.get());

    // LAYER 9: UI & Debug
    if (findTakedownTarget() >= 0 && stateManager_.state() == GameState::Explore) {
        BitmapFont::drawText(renderer_.get(), "[F] TAKEDOWN",
                             static_cast<int>(std::lround(px)) - 38,
                             static_cast<int>(std::lround(py)) - 38, 1,
                             SDL_Color{120, 255, 190, 255});
    }

    renderObjectiveArrow(camX, camY, zoom);
    renderHud();

    if (debugOverlay_) {
        renderDebugOverlay(camX, camY, zoom);
    }
    renderMinimap();
    dialogue_.render(renderer_.get(), camera_.viewWidth(), camera_.viewHeight(), assets_);

    if (stateManager_.screen() == ScreenMode::Playing) {
        if (stateManager_.state() == GameState::TacticalPause &&
            activeInteractableIndex_ >= 0 &&
            interactables_[static_cast<size_t>(activeInteractableIndex_)].puzzle) {
            PuzzleRenderer::render(
                renderer_.get(),
                *interactables_[static_cast<size_t>(activeInteractableIndex_)].puzzle,
                camera_.viewWidth(),
                camera_.viewHeight());
        } else if (stateManager_.state() == GameState::UpgradePuzzle &&
                   activeUpgradeIndex_ >= 0 &&
                   upgradeStations_[static_cast<size_t>(activeUpgradeIndex_)].puzzle) {
            PuzzleRenderer::render(
                renderer_.get(),
                *upgradeStations_[static_cast<size_t>(activeUpgradeIndex_)].puzzle,
                camera_.viewWidth(),
                camera_.viewHeight());
        } else if (activeVivaQuestion_ >= 0) {
            renderVivaQuizOverlay();
        }
    } else if (stateManager_.screen() == ScreenMode::Paused) {
        MenuRenderer::renderPauseMenu(
            renderer_.get(), camera_.viewWidth(), camera_.viewHeight(), menuSelection_,
            saveData_.sfxVolume, saveData_.musicVolume, saveData_.fullscreen);
    } else if (stateManager_.screen() == ScreenMode::LevelComplete) {
        MenuRenderer::renderLevelComplete(
            renderer_.get(), camera_.viewWidth(), camera_.viewHeight(), currentLevel_, false,
            computeRank(), levelElapsedSec_, levelDetections_, lastEarnedStars_, victoryClock_);
    } else if (stateManager_.screen() == ScreenMode::CampaignComplete) {
        MenuRenderer::renderLevelComplete(
            renderer_.get(), camera_.viewWidth(), camera_.viewHeight(), currentLevel_, true,
            computeRank(), levelElapsedSec_, levelDetections_, lastEarnedStars_, victoryClock_);
    } else if (stateManager_.isPlayerDead()) {
        renderDeathOverlay();
    }
}

void Game::renderExtraction(float camX, float camY, float zoom) {
    const float ts = static_cast<float>(tileMap_.tileSize());
    const bool ready = allObjectivesComplete();
    const SDL_Rect ext = worldToScreenRect(
        static_cast<float>(tileMap_.extractionTileX()) * ts + 4.0f,
        static_cast<float>(tileMap_.extractionTileY()) * ts + 4.0f,
        ts - 8.0f, ts - 8.0f, camX, camY, zoom);
    SDL_Texture* extTex = assets_.texture("extraction");
    if (ready) {
        SDL_SetTextureColorMod(extTex, 180, 255, 200);
        SDL_SetTextureAlphaMod(extTex, 255);
        SDL_RenderCopy(renderer_.get(), extTex, nullptr, &ext);
        BitmapFont::drawText(renderer_.get(), "EXIT", ext.x + 6, ext.y - 14, 1,
                             SDL_Color{120, 255, 175, 255});
    } else {
        SDL_SetTextureColorMod(extTex, 120, 130, 150);
        SDL_SetTextureAlphaMod(extTex, 145);
        SDL_RenderCopy(renderer_.get(), extTex, nullptr, &ext);
        SDL_SetTextureAlphaMod(extTex, 255);
        BitmapFont::drawText(renderer_.get(), "EXT", ext.x + 8, ext.y + 14, 1,
                             SDL_Color{140, 145, 160, 190});
    }
}

void Game::renderInteractables(float camX, float camY, float zoom) {
    const float ts = static_cast<float>(tileMap_.tileSize());
    const int nearbyIdx = findNearbyInteractable();
    const int nearbyUpgIdx = findNearbyUpgradeStation();

    for (size_t i = 0; i < interactables_.size(); ++i) {
        const auto& item = interactables_[i];
        const SDL_Rect r = worldToScreenRect(
            static_cast<float>(item.def.tileX) * ts + 6.0f,
            static_cast<float>(item.def.tileY) * ts + 6.0f,
            ts - 12.0f, ts - 12.0f, camX, camY, zoom);

        const char* texKey = (item.def.kind == InteractableKind::Door) ? "door_locked"
                             : (item.def.kind == InteractableKind::AlarmPanel) ? "alarm"
                                                                               : "terminal";
        SDL_Texture* tex = assets_.texture(texKey);
        if (item.solved) {
            SDL_SetTextureColorMod(tex, 95, 225, 135);
            SDL_SetTextureAlphaMod(tex, item.def.kind == InteractableKind::Door ? 90 : 185);
            SDL_RenderCopy(renderer_.get(), tex, nullptr, &r);
            SDL_SetTextureAlphaMod(tex, 255);
            SDL_SetTextureColorMod(tex, 255, 255, 255);
            continue;
        }
        SDL_SetTextureColorMod(tex, 255, 255, 255);
        SDL_RenderCopy(renderer_.get(), tex, nullptr, &r);

        if (static_cast<int>(i) == nearbyIdx && stateManager_.state() != GameState::TacticalPause &&
            stateManager_.state() != GameState::UpgradePuzzle) {
            BitmapFont::drawText(renderer_.get(), "[E] HACK", r.x - 10, r.y - 16, 1,
                                 SDL_Color{255, 235, 120, 255});
        }
    }

    for (size_t i = 0; i < upgradeStations_.size(); ++i) {
        const auto& st = upgradeStations_[i];
        const SDL_Rect r = worldToScreenRect(
            static_cast<float>(st.def.tileX) * ts + 8.0f,
            static_cast<float>(st.def.tileY) * ts + 8.0f,
            ts - 16.0f, ts - 16.0f, camX, camY, zoom);
        SDL_Texture* upgTex = assets_.texture("upgrade");
        if (st.unlocked) {
            SDL_SetTextureColorMod(upgTex, 95, 225, 135);
            SDL_SetTextureAlphaMod(upgTex, 175);
            SDL_RenderCopy(renderer_.get(), upgTex, nullptr, &r);
            SDL_SetTextureAlphaMod(upgTex, 255);
            SDL_SetTextureColorMod(upgTex, 255, 255, 255);
            continue;
        }
        SDL_SetTextureColorMod(upgTex, 255, 255, 255);
        SDL_RenderCopy(renderer_.get(), upgTex, nullptr, &r);

        if (static_cast<int>(i) == nearbyUpgIdx && nearbyIdx < 0 &&
            stateManager_.state() != GameState::TacticalPause &&
            stateManager_.state() != GameState::UpgradePuzzle) {
            BitmapFont::drawText(renderer_.get(), "[E] UPGRADE", r.x - 18, r.y - 16, 1,
                                 SDL_Color{225, 175, 255, 255});
        }
    }
}

void Game::renderPropsAndLamps(float camX, float camY, float zoom) {
    const float ts = static_cast<float>(tileMap_.tileSize());

    for (const auto& lamp : lamps_) {
        const float lx = (static_cast<float>(lamp.tileX) + 0.5f) * ts;
        const float ly = (static_cast<float>(lamp.tileY) + 0.5f) * ts;
        SDL_Texture* lTex = assets_.texture("lamp");
        const SDL_Rect lr = worldToScreenRect(lx - 11.0f, ly - 11.0f, 22.0f, 22.0f, camX, camY, zoom);
        SDL_RenderCopy(renderer_.get(), lTex, nullptr, &lr);
    }

    for (const auto& prop : props_) {
        if (prop.destroyed) continue;
        const SDL_Rect pr = worldToScreenRect(
            prop.rect.x, prop.rect.y, prop.rect.w, prop.rect.h, camX, camY, zoom);
        const char* key = "crate";
        switch (prop.kind) {
            case PropKind::Crate:           key = "crate"; break;
            case PropKind::Barrel:          key = "barrel"; break;
            case PropKind::ExplosiveBarrel: key = "barrel_explosive"; break;
            case PropKind::Desk:            key = "desk"; break;
            case PropKind::Bed:             key = "bed"; break;
            case PropKind::Vehicle:         key = "vehicle"; break;
            case PropKind::Glass:           key = "glass"; break;
        }
        SDL_Texture* tex = assets_.texture(key);
        SDL_RenderCopy(renderer_.get(), tex, nullptr, &pr);
    }
}

void Game::renderHazards(float camX, float camY, float zoom) {
    const float ts = static_cast<float>(tileMap_.tileSize());
    const NS_TileGrid grid = tileMap_.gridView();
    SDL_Texture* camSprite = assets_.texture("alarm");

    for (const auto& cam : cameras_) {
        const float cx = (static_cast<float>(cam.def.tileX) + 0.5f) * ts;
        const float cy = (static_cast<float>(cam.def.tileY) + 0.5f) * ts;

        const SDL_Rect box = worldToScreenRect(cx - 10.0f, cy - 10.0f, 20.0f, 20.0f, camX, camY, zoom);
        SDL_SetTextureColorMod(camSprite, cam.disabled ? 90 : 255, cam.disabled ? 95 : 185, cam.disabled ? 105 : 110);
        const double angleDeg = static_cast<double>(cam.currentAngleRad) * (180.0 / 3.141592653589793);
        SDL_RenderCopyEx(renderer_.get(), camSprite, nullptr, &box, angleDeg, nullptr, SDL_FLIP_NONE);
        SDL_SetTextureColorMod(camSprite, 255, 255, 255);

        if (cam.disabled) continue;

        constexpr int kRays = 24;
        std::array<NS_PointF, kRays> pts{};
        const float halfFov = (cam.def.fovDeg * 0.5f) * (3.14159265f / 180.0f);
        ns_cast_vision_cone(&grid, cx, cy, cam.currentAngleRad, halfFov, cam.def.range, kRays, pts.data());

        const SDL_Color originCol{235, 115, 50, 75};
        const SDL_Color tipCol{235, 115, 50, 0};
        std::array<SDL_Vertex, (kRays - 1) * 3> verts{};
        const SDL_FPoint originScreen{(cx - camX) * zoom, (cy - camY) * zoom};
        for (int i = 0; i < kRays - 1; ++i) {
            const size_t base = static_cast<size_t>(i) * 3;
            verts[base + 0] = SDL_Vertex{originScreen, originCol, {0.0f, 0.0f}};
            verts[base + 1] = SDL_Vertex{SDL_FPoint{(pts[i].x - camX) * zoom, (pts[i].y - camY) * zoom}, tipCol, {0.0f, 0.0f}};
            verts[base + 2] = SDL_Vertex{SDL_FPoint{(pts[i + 1].x - camX) * zoom, (pts[i + 1].y - camY) * zoom}, tipCol, {0.0f, 0.0f}};
        }
        SDL_RenderGeometry(renderer_.get(), nullptr, verts.data(), static_cast<int>(verts.size()), nullptr, 0);
    }

    for (const auto& l : lasers_) {
        const float lx = static_cast<float>(l.def.tileX) * ts;
        const float ly = static_cast<float>(l.def.tileY) * ts;
        if (l.disabled) {
            continue;
        }
        const float x0 = (lx + 2.0f - camX) * zoom;
        const float x1 = (lx + ts - 2.0f - camX) * zoom;
        const float yMid = (ly + ts * 0.5f - camY) * zoom;
        const float halfThick = (l.active ? 5.0f : 1.5f) * zoom;
        const SDL_Color coreCol = l.active ? SDL_Color{255, 65, 85, 220} : SDL_Color{150, 45, 55, 85};
        const SDL_Color edgeCol{coreCol.r, coreCol.g, coreCol.b, 0};
        const std::array<SDL_Vertex, 12> bVerts{
            SDL_Vertex{SDL_FPoint{x0, yMid - halfThick}, edgeCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x1, yMid - halfThick}, edgeCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x1, yMid}, coreCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x0, yMid - halfThick}, edgeCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x1, yMid}, coreCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x0, yMid}, coreCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x0, yMid}, coreCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x1, yMid}, coreCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x1, yMid + halfThick}, edgeCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x0, yMid}, coreCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x1, yMid + halfThick}, edgeCol, {0.0f, 0.0f}},
            SDL_Vertex{SDL_FPoint{x0, yMid + halfThick}, edgeCol, {0.0f, 0.0f}}
        };
        SDL_RenderGeometry(renderer_.get(), nullptr, bVerts.data(), static_cast<int>(bVerts.size()), nullptr, 0);
    }
}

void Game::renderVisionCone(const Guard& guard, float camX, float camY, float zoom) {
    constexpr int kRayCount = 36;
    std::array<NS_PointF, kRayCount> pts{};
    const NS_TileGrid grid = tileMap_.gridView();
    const Vec2 origin = guard.center();
    ns_cast_vision_cone(&grid,
                        origin.x,
                        origin.y,
                        guard.facingRad(),
                        guard.halfFovRad(),
                        guard.visionRange(),
                        kRayCount,
                        pts.data());

    const SDL_Color col = colorForAlertState(guard.alertState());
    const SDL_Color originCol{col.r, col.g, col.b, 55};
    const SDL_Color tipCol{col.r, col.g, col.b, 0};

    std::array<SDL_Vertex, (kRayCount - 1) * 3> verts{};
    const SDL_FPoint originScreen{(origin.x - camX) * zoom, (origin.y - camY) * zoom};

    for (int i = 0; i < kRayCount - 1; ++i) {
        const size_t base = static_cast<size_t>(i) * 3;
        verts[base + 0] = SDL_Vertex{originScreen, originCol, {0.0f, 0.0f}};
        verts[base + 1] = SDL_Vertex{SDL_FPoint{(pts[i].x - camX) * zoom, (pts[i].y - camY) * zoom}, tipCol, {0.0f, 0.0f}};
        verts[base + 2] = SDL_Vertex{SDL_FPoint{(pts[i + 1].x - camX) * zoom, (pts[i + 1].y - camY) * zoom}, tipCol, {0.0f, 0.0f}};
    }

    SDL_RenderGeometry(renderer_.get(), nullptr, verts.data(), static_cast<int>(verts.size()), nullptr, 0);
}

void Game::renderLightMap(float camX, float camY, float zoom) {
    if (!lightMap_) return;

    SDL_SetRenderTarget(renderer_.get(), lightMap_.get());
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_NONE);
    if (neonVision_) {
        SDL_SetRenderDrawColor(renderer_.get(), 140, 210, 230, 255);
    } else {
        SDL_SetRenderDrawColor(renderer_.get(), 64, 76, 110, 255);
    }
    SDL_RenderClear(renderer_.get());

    SDL_Texture* softLight = assets_.texture("soft_light");
    if (softLight != nullptr) {
        SDL_SetTextureBlendMode(softLight, SDL_BLENDMODE_ADD);

        // Player personal visibility halo
        const float pcx = playerRect_.x + playerRect_.w * 0.5f;
        const float pcy = playerRect_.y + playerRect_.h * 0.5f;
        SDL_SetTextureColorMod(softLight, 150, 142, 128);
        SDL_SetTextureAlphaMod(softLight, 195);
        const SDL_Rect pr = worldToScreenRect(pcx - 160.0f, pcy - 160.0f, 320.0f, 320.0f, camX, camY, zoom);
        SDL_RenderCopy(renderer_.get(), softLight, nullptr, &pr);

        // Warm flickering lamps
        const float ts = static_cast<float>(tileMap_.tileSize());
        for (const auto& lamp : lamps_) {
            const float lx = (static_cast<float>(lamp.tileX) + 0.5f) * ts;
            const float ly = (static_cast<float>(lamp.tileY) + 0.5f) * ts;
            const float flick = lamp.flicker ? (0.90f + 0.10f * std::sin(animClock_ * 17.0f + lamp.tileX)) : 1.0f;
            const float rad = lamp.radius * 1.55f * flick;
            SDL_SetTextureColorMod(softLight, 255, 195, 110);
            SDL_SetTextureAlphaMod(softLight, 235);
            const SDL_Rect lr = worldToScreenRect(lx - rad, ly - rad, rad * 2.0f, rad * 2.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), softLight, nullptr, &lr);
        }

        // Extraction beacon
        const float ex = (static_cast<float>(tileMap_.extractionTileX()) + 0.5f) * ts;
        const float ey = (static_cast<float>(tileMap_.extractionTileY()) + 0.5f) * ts;
        if (allObjectivesComplete()) {
            SDL_SetTextureColorMod(softLight, 90, 245, 150);
        } else {
            SDL_SetTextureColorMod(softLight, 120, 140, 185);
        }
        SDL_SetTextureAlphaMod(softLight, 175);
        const SDL_Rect er = worldToScreenRect(ex - 110.0f, ey - 110.0f, 220.0f, 220.0f, camX, camY, zoom);
        SDL_RenderCopy(renderer_.get(), softLight, nullptr, &er);

        // Dynamic muzzle flash light
        const auto& pStats = combat_.player();
        if (pStats.muzzleFlashTimer > 0.0f) {
            const float mx = pcx + pStats.muzzleDir.x * 22.0f;
            const float my = pcy + pStats.muzzleDir.y * 22.0f;
            SDL_SetTextureColorMod(softLight, 255, 220, 125);
            SDL_SetTextureAlphaMod(softLight, 255);
            const SDL_Rect mr = worldToScreenRect(mx - 150.0f, my - 150.0f, 300.0f, 300.0f, camX, camY, zoom);
            SDL_RenderCopy(renderer_.get(), softLight, nullptr, &mr);
        }
        SDL_SetTextureAlphaMod(softLight, 255);
    }

    // Additive raycasted guard flashlights on the lightmap
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_ADD);
    const NS_TileGrid grid = tileMap_.gridView();
    for (const auto& guard : guards_) {
        constexpr int kRayCount = 36;
        std::array<NS_PointF, kRayCount> pts{};
        const Vec2 origin = guard.center();
        ns_cast_vision_cone(&grid, origin.x, origin.y, guard.facingRad(),
                            guard.halfFovRad(), guard.visionRange(), kRayCount, pts.data());
        const SDL_Color col = colorForAlertState(guard.alertState());
        const SDL_Color originCol{col.r, col.g, col.b, 175};
        const SDL_Color tipCol{col.r, col.g, col.b, 0};
        std::array<SDL_Vertex, (kRayCount - 1) * 3> verts{};
        const SDL_FPoint originScreen{(origin.x - camX) * zoom, (origin.y - camY) * zoom};
        for (int i = 0; i < kRayCount - 1; ++i) {
            const size_t base = static_cast<size_t>(i) * 3;
            verts[base + 0] = SDL_Vertex{originScreen, originCol, {0.0f, 0.0f}};
            verts[base + 1] = SDL_Vertex{SDL_FPoint{(pts[i].x - camX) * zoom, (pts[i].y - camY) * zoom}, tipCol, {0.0f, 0.0f}};
            verts[base + 2] = SDL_Vertex{SDL_FPoint{(pts[i + 1].x - camX) * zoom, (pts[i + 1].y - camY) * zoom}, tipCol, {0.0f, 0.0f}};
        }
        SDL_RenderGeometry(renderer_.get(), nullptr, verts.data(), static_cast<int>(verts.size()), nullptr, 0);
    }

    SDL_SetRenderTarget(renderer_.get(), nullptr);
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);
    SDL_RenderCopy(renderer_.get(), lightMap_.get(), nullptr, nullptr);
}

void Game::renderObjectiveArrow(float camX, float camY, float zoom) {
    const Vec2 pc{playerRect_.x + playerRect_.w * 0.5f, playerRect_.y + playerRect_.h * 0.5f};
    const Vec2 target = nearestObjectiveTarget(pc);
    const float dx = target.x - pc.x;
    const float dy = target.y - pc.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 72.0f) {
        return;
    }
    const float ux = dx / len;
    const float uy = dy / len;
    const float ax = (pc.x - camX) * zoom + ux * 42.0f;
    const float ay = (pc.y - camY) * zoom + uy * 42.0f;

    const SDL_Color col = allObjectivesComplete() ? SDL_Color{110, 255, 165, 235}
                                                  : SDL_Color{255, 220, 95, 235};
    const std::array<SDL_Vertex, 3> tri{
        SDL_Vertex{SDL_FPoint{ax + ux * 8.0f, ay + uy * 8.0f}, col, {0.0f, 0.0f}},
        SDL_Vertex{SDL_FPoint{ax - ux * 6.0f - uy * 6.0f, ay - uy * 6.0f + ux * 6.0f}, col, {0.0f, 0.0f}},
        SDL_Vertex{SDL_FPoint{ax - ux * 6.0f + uy * 6.0f, ay - uy * 6.0f - ux * 6.0f}, col, {0.0f, 0.0f}}
    };
    SDL_RenderGeometry(renderer_.get(), nullptr, tri.data(), 3, nullptr, 0);
}

void Game::renderMinimap() {
    constexpr int kMapW = 160;
    constexpr int kMapH = 104;
    const int mx = camera_.viewWidth() - kMapW - 14;
    const int my = camera_.viewHeight() - kMapH - 14;

    SDL_Rect bg{mx - 2, my - 2, kMapW + 4, kMapH + 4};
    SDL_SetRenderDrawColor(renderer_.get(), 10, 12, 18, 210);
    SDL_RenderFillRect(renderer_.get(), &bg);
    SDL_SetRenderDrawColor(renderer_.get(), 100, 130, 160, 220);
    SDL_RenderDrawRect(renderer_.get(), &bg);

    const float sx = static_cast<float>(kMapW) / static_cast<float>(tileMap_.width());
    const float sy = static_cast<float>(kMapH) / static_cast<float>(tileMap_.height());

    for (int ty = 0; ty < tileMap_.height(); ++ty) {
        for (int tx = 0; tx < tileMap_.width(); ++tx) {
            if (tileMap_.tileAt(tx, ty) == 1) {
                SDL_Rect wr{
                    mx + static_cast<int>(tx * sx),
                    my + static_cast<int>(ty * sy),
                    std::max(1, static_cast<int>(std::ceil(sx))),
                    std::max(1, static_cast<int>(std::ceil(sy)))
                };
                SDL_SetRenderDrawColor(renderer_.get(), 75, 85, 105, 220);
                SDL_RenderFillRect(renderer_.get(), &wr);
            }
        }
    }

    // Objectives & Extraction on minimap
    for (const auto& item : interactables_) {
        if (item.solved) continue;
        SDL_Rect ir{mx + static_cast<int>(item.def.tileX * sx), my + static_cast<int>(item.def.tileY * sy), 4, 4};
        SDL_SetRenderDrawColor(renderer_.get(), 95, 200, 255, 255);
        SDL_RenderFillRect(renderer_.get(), &ir);
    }
    SDL_Rect exr{mx + static_cast<int>(tileMap_.extractionTileX() * sx),
                 my + static_cast<int>(tileMap_.extractionTileY() * sy), 5, 5};
    SDL_SetRenderDrawColor(renderer_.get(), allObjectivesComplete() ? 80 : 140,
                           allObjectivesComplete() ? 245 : 140, 130, 255);
    SDL_RenderFillRect(renderer_.get(), &exr);

    // Guards
    const float ts = static_cast<float>(tileMap_.tileSize());
    for (const auto& g : guards_) {
        const Vec2 gc = g.center();
        const SDL_Color col = colorForAlertState(g.alertState());
        SDL_Rect gr{mx + static_cast<int>((gc.x / ts) * sx), my + static_cast<int>((gc.y / ts) * sy), 4, 4};
        SDL_SetRenderDrawColor(renderer_.get(), col.r, col.g, col.b, 255);
        SDL_RenderFillRect(renderer_.get(), &gr);
    }

    // Player
    const float px = (playerRect_.x + playerRect_.w * 0.5f) / ts;
    const float py = (playerRect_.y + playerRect_.h * 0.5f) / ts;
    SDL_Rect pr{mx + static_cast<int>(px * sx) - 1, my + static_cast<int>(py * sy) - 1, 5, 5};
    SDL_SetRenderDrawColor(renderer_.get(), 80, 245, 165, 255);
    SDL_RenderFillRect(renderer_.get(), &pr);
}

void Game::renderHud() {
    float maxAlert = 0.0f;
    AlertState maxState = AlertState::Idle;
    for (const auto& guard : guards_) {
        if (guard.alertLevel() >= maxAlert) {
            maxAlert = guard.alertLevel();
            maxState = guard.alertState();
        }
    }

    const auto& p = combat_.player();
    const float hpRatio = static_cast<float>(p.health) / static_cast<float>(p.maxHealth);
    const float ammoRatio = (p.maxAmmo > 0)
                                ? static_cast<float>(p.ammo) / static_cast<float>(p.maxAmmo)
                                : 0.0f;

    drawHudBar(renderer_.get(), 16, 16, 200, 14, maxAlert, colorForAlertState(maxState));
    BitmapFont::drawText(renderer_.get(), "ALERT", 224, 19, 1, SDL_Color{215, 225, 235, 255});

    drawHudBar(renderer_.get(), 16, 38, 200, 14, hpRatio, SDL_Color{75, 210, 115, 255});
    BitmapFont::drawText(renderer_.get(),
                         "HP " + std::to_string(p.health) + "/" + std::to_string(p.maxHealth),
                         224, 41, 1, SDL_Color{150, 235, 175, 255});

    drawHudBar(renderer_.get(), 16, 60, 200, 12, ammoRatio, SDL_Color{240, 190, 60, 255});
    BitmapFont::drawText(renderer_.get(),
                         "AMMO " + std::to_string(p.ammo) + "/" + std::to_string(p.maxAmmo),
                         224, 62, 1, SDL_Color{245, 210, 110, 255});

    const std::string wpnName = (p.weapon == WeaponType::SilencedPistol) ? "1:PISTOL(SILENT)"
                                : (p.weapon == WeaponType::Rifle)        ? "2:RIFLE"
                                                                         : "3:SHOTGUN";
    const std::string statusLine = wpnName + "  |  COINS:" + std::to_string(saveData_.coins) +
                                   "  |  SECRETS:" + std::to_string(EasterEggTracker::foundCount(saveData_)) +
                                   "/" + std::to_string(EasterEggTracker::totalSecrets()) +
                                   (playerInShadow_ ? "  [HIDDEN]" : "");
    BitmapFont::drawText(renderer_.get(), statusLine, 16, 82, 1,
                         playerInShadow_ ? SDL_Color{130, 235, 185, 255}
                                         : SDL_Color{210, 220, 230, 255});

    if (maxState != AlertState::Idle) {
        const std::string detTag = (maxState == AlertState::Combat)      ? "! COMBAT !"
                                   : (maxState == AlertState::Alert)     ? "! ALERT !"
                                                                         : "? SUSPICIOUS";
        const int dw = BitmapFont::textWidth(detTag, 2);
        BitmapFont::drawText(renderer_.get(), detTag, (camera_.viewWidth() - dw) / 2, 16, 2,
                             colorForAlertState(maxState));
    }

    // Current Objective & Level banner (top-right)
    int solvedObj = 0;
    int totalObj = 0;
    countObjectives(solvedObj, totalObj);
    const std::string objText =
        (solvedObj >= totalObj)
            ? "OBJ: REACH GREEN EXIT"
            : ("OBJ: HACK TERMINALS/ALARMS (" + std::to_string(solvedObj) + "/" + std::to_string(totalObj) + ")");
    const std::string lvlText = "LVL " + std::to_string(currentLevel_) + ": " + tileMap_.name();

    const int rightX = camera_.viewWidth() - 16;
    BitmapFont::drawText(renderer_.get(), lvlText,
                         rightX - BitmapFont::textWidth(lvlText, 1), 16, 1,
                         SDL_Color{175, 205, 235, 255});
    BitmapFont::drawText(renderer_.get(), objText,
                         rightX - BitmapFont::textWidth(objText, 1), 34, 1,
                         solvedObj >= totalObj ? SDL_Color{110, 245, 160, 255}
                                               : SDL_Color{255, 220, 110, 255});

    // In-level tutorial banner (Level 1)
    if (!tileMap_.tutorialText().empty()) {
        const std::string& tut = tileMap_.tutorialText();
        const int tutW = BitmapFont::textWidth(tut, 1);
        SDL_Rect tutBg{(camera_.viewWidth() - tutW) / 2 - 12, camera_.viewHeight() - 34, tutW + 24, 22};
        SDL_SetRenderDrawColor(renderer_.get(), 12, 16, 22, 200);
        SDL_RenderFillRect(renderer_.get(), &tutBg);
        BitmapFont::drawText(renderer_.get(), tut, tutBg.x + 12, tutBg.y + 7, 1,
                             SDL_Color{200, 225, 240, 255});
    }
}

void Game::renderVivaQuizOverlay() {
    if (activeVivaQuestion_ < 0 || activeVivaQuestion_ >= static_cast<int>(vivaQuestions().size())) {
        return;
    }
    const auto& q = vivaQuestions()[static_cast<size_t>(activeVivaQuestion_)];
    const int w = camera_.viewWidth();
    const int h = camera_.viewHeight();
    SDL_Rect dim{0, 0, w, h};
    SDL_SetRenderDrawColor(renderer_.get(), 8, 12, 20, 195);
    SDL_RenderFillRect(renderer_.get(), &dim);

    const int bw = 680;
    const int bh = 250;
    SDL_Rect box{(w - bw) / 2, (h - bh) / 2, bw, bh};
    SDL_SetRenderDrawColor(renderer_.get(), 18, 26, 38, 248);
    SDL_RenderFillRect(renderer_.get(), &box);
    SDL_SetRenderDrawColor(renderer_.get(), 95, 225, 195, 255);
    SDL_RenderDrawRect(renderer_.get(), &box);

    const std::string hdr = std::string("AIML VIVA TERMINAL - TOPIC: ") + q.topic;
    BitmapFont::drawText(renderer_.get(), hdr, box.x + 24, box.y + 22, 2, SDL_Color{255, 215, 100, 255});
    BitmapFont::drawText(renderer_.get(), q.prompt, box.x + 24, box.y + 68, 1, SDL_Color{235, 245, 255, 255});
    for (int i = 0; i < 3; ++i) {
        BitmapFont::drawText(renderer_.get(), q.options[i], box.x + 36, box.y + 106 + i * 32, 2,
                             SDL_Color{140, 230, 255, 255});
    }
    BitmapFont::drawText(renderer_.get(), "PRESS 1, 2, OR 3 TO ANSWER  |  ESC: CANCEL",
                         box.x + 24, box.y + bh - 28, 1, SDL_Color{150, 170, 190, 255});
}

void Game::renderDeathOverlay() {
    const int w = camera_.viewWidth();
    const int h = camera_.viewHeight();

    SDL_Rect dim{0, 0, w, h};
    SDL_SetRenderDrawColor(renderer_.get(), 10, 8, 12, 185);
    SDL_RenderFillRect(renderer_.get(), &dim);

    const int boxW = 380;
    const int boxH = 140;
    SDL_Rect box{(w - boxW) / 2, (h - boxH) / 2, boxW, boxH};
    SDL_SetRenderDrawColor(renderer_.get(), 32, 18, 22, 245);
    SDL_RenderFillRect(renderer_.get(), &box);
    SDL_SetRenderDrawColor(renderer_.get(), 235, 70, 70, 255);
    SDL_RenderDrawRect(renderer_.get(), &box);

    BitmapFont::drawText(renderer_.get(), "MISSION FAILED", box.x + 86, box.y + 34, 2,
                         SDL_Color{245, 85, 85, 255});
    BitmapFont::drawText(renderer_.get(), "PRESS R TO RESTART", box.x + 62, box.y + 84, 2,
                         SDL_Color{90, 225, 145, 255});
}

void Game::renderDebugOverlay(float camX, float camY, float zoom) {
    if (playerSoundRadius_ > 0.0f) {
        SDL_SetRenderDrawColor(renderer_.get(), 100, 230, 255, 180);
        drawCircleOutline(renderer_.get(),
                          (playerRect_.x + playerRect_.w * 0.5f - camX) * zoom,
                          (playerRect_.y + playerRect_.h * 0.5f - camY) * zoom,
                          playerSoundRadius_ * zoom,
                          36);
    }

    for (const auto& guard : guards_) {
        const auto& path = guard.currentPath();
        if (path.empty()) {
            continue;
        }
        SDL_SetRenderDrawColor(renderer_.get(), 255, 220, 90, 200);
        Vec2 prev = guard.center();
        for (const Vec2& wp : path) {
            SDL_RenderDrawLineF(renderer_.get(),
                                (prev.x - camX) * zoom,
                                (prev.y - camY) * zoom,
                                (wp.x - camX) * zoom,
                                (wp.y - camY) * zoom);
            SDL_Rect dot{
                static_cast<int>(std::lround((wp.x - camX) * zoom)) - 3,
                static_cast<int>(std::lround((wp.y - camY) * zoom)) - 3,
                6,
                6
            };
            SDL_RenderFillRect(renderer_.get(), &dot);
            prev = wp;
        }
    }
}

}  // namespace neurostrike
