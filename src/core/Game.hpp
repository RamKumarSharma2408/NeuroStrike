#pragma once

#include "ai/Guard.hpp"
#include "combat/CombatSystem.hpp"
#include "core/AssetManager.hpp"
#include "core/Atmosphere.hpp"
#include "core/Camera.hpp"
#include "core/EasterEggs.hpp"
#include "core/GameStateManager.hpp"
#include "core/ParticleSystem.hpp"
#include "core/SdlDeleters.hpp"
#include "persistence/SaveManager.hpp"
#include "puzzle/MissionPuzzleFactory.hpp"
#include "ui/DialogueManager.hpp"
#include "world/PropSystem.hpp"
#include "world/TileMap.hpp"

#include <memory>
#include <string>
#include <vector>

namespace neurostrike {

struct WorldInteractable {
    InteractableDef def;
    bool solved = false;
    std::unique_ptr<Puzzle> puzzle;
};

struct WorldUpgradeStation {
    UpgradeStationDef def;
    bool unlocked = false;
    std::unique_ptr<Puzzle> puzzle;
};

struct WorldCamera {
    SecurityCameraDef def;
    float currentAngleRad = 0.0f;
    float phase = 0.0f;
    bool disabled = false;
};

struct WorldLaser {
    LaserGridDef def;
    float timer = 0.0f;
    bool active = true;
    bool disabled = false;
};

struct WorldCollectible {
    float x = 0.0f;
    float y = 0.0f;
    int value = 10;
    bool isGem = false;
    bool collected = false;
};

struct WorldMine {
    int tileX = 1;
    int tileY = 1;
    bool triggered = false;
};

struct FallenBody {
    float x = 0.0f;
    float y = 0.0f;
    float angleRad = 0.0f;
    float life = 10.0f;
    GuardArchetype archetype = GuardArchetype::Patrol;
};

/**
 * Owns the SDL window, renderer, camera, 60 FPS loop, menus, stealth AI, combat, puzzles, and saves.
 */
class Game {
public:
    bool init(const std::string& levelPath, std::string& outError);
    void run();
    bool captureScreenshots(const std::string& outDir, std::string& outError);
    bool runAutoplay(bool benchmark30, std::string& outError);

private:
    bool loadLevel(int levelNum, std::string& outError);
    void resetLevel();
    void startNewGame();
    void continueGame();
    bool saveCurrentRenderBmp(const std::string& filePath);
    bool captureAnimationStrips(const std::string& outDir, std::string& outError);

    void handleEvents();
    void handleMenuEvent(const SDL_Event& event);
    void handlePuzzleEvent(const SDL_Event& event, Puzzle& activePuzzle);
    void activateMenuSelection();

    void tryInteract();
    void tryTakedown();
    int findNearbyInteractable() const;
    int findNearbyUpgradeStation() const;
    int findTakedownTarget() const;
    void countObjectives(int& outSolved, int& outTotal) const;
    bool allObjectivesComplete() const;
    Vec2 nearestObjectiveTarget(Vec2 from) const;

    void update(float dt);
    void render();
    void renderFrame();
    void loadSpecialLevel(const std::string& path, int specialId);
    void renderVivaQuizOverlay();
    void toggleFullscreen();
    char computeRank() const;
    void switchSaveSlot(int slot);
    void renderVisionCone(const Guard& guard, float camX, float camY, float zoom);
    void renderLightMap(float camX, float camY, float zoom);
    void renderHazards(float camX, float camY, float zoom);
    void renderPropsAndLamps(float camX, float camY, float zoom);
    void renderInteractables(float camX, float camY, float zoom);
    void renderExtraction(float camX, float camY, float zoom);
    void renderObjectiveArrow(float camX, float camY, float zoom);
    void renderMinimap();
    void renderHud();
    void renderDeathOverlay();
    void renderDebugOverlay(float camX, float camY, float zoom);

    bool running_ = false;
    bool sdlInitialized_ = false;
    bool debugOverlay_ = false;
    bool hasSaveFile_ = false;
    bool wasInCombat_ = false;
    bool playerInShadow_ = false;

    int currentLevel_ = 1;
    int maxLevels_ = 5;
    int menuSelection_ = 0;
    int saveSlot_ = 1;
    float laserDamageCooldown_ = 0.0f;
    float levelElapsedSec_ = 0.0f;
    int levelDetections_ = 0;
    float animClock_ = 0.0f;
    float victoryClock_ = 0.0f;
    float splashClock_ = 0.0f;
    float creditsScrollY_ = 0.0f;
    float menuToastTimer_ = 0.0f;
    std::string menuToast_;
    bool neonVision_ = false;
    int bonusMaxAmmo_ = 0;
    int specialLevelMode_ = 0;  // 0=normal, 6=Viva Boss, 7=Dev Room
    int activeVivaQuestion_ = -1;
    EasterEggTracker easterEggs_;
    float hitStopTimer_ = 0.0f;
    float introFlyTimer_ = 0.0f;
    int lastEarnedStars_ = 3;
    float playerStridePhase_ = 0.0f;
    float playerVisualAngleRad_ = 0.0f;
    float takedownAnimTimer_ = 0.0f;
    Vec2 takedownLungeDir_{1.0f, 0.0f};
    float footprintTimer_ = 0.0f;
    float ambientBarkTimer_ = 6.0f;
    float playerRecoil_ = 0.0f;

    WindowPtr window_;
    RendererPtr renderer_;
    TexturePtr lightMap_;
    AssetManager assets_;
    Atmosphere atmosphere_;
    DialogueManager dialogue_;
    Camera camera_{1280, 720};
    ParticleSystem particles_;
    TileMap tileMap_;
    GameStateManager stateManager_;
    CombatSystem combat_;
    MissionPuzzleFactory puzzleFactory_;
    SaveData saveData_;
    std::string savePath_ = "data/saves/save.json";

    std::vector<WorldInteractable> interactables_;
    int activeInteractableIndex_ = -1;

    std::vector<WorldUpgradeStation> upgradeStations_;
    int activeUpgradeIndex_ = -1;

    std::vector<WorldCamera> cameras_;
    std::vector<WorldLaser> lasers_;
    std::vector<WorldProp> props_;
    std::vector<LampDef> lamps_;
    std::vector<WorldCollectible> collectibles_;
    std::vector<WorldMine> mines_;
    std::vector<Vec2> clickPath_;
    Vec2 clickTarget_{0.0f, 0.0f};
    bool hasClickTarget_ = false;

    NS_RectF playerRect_{0.0f, 0.0f, 28.0f, 28.0f};
    Vec2 playerVel_{0.0f, 0.0f};
    float playerSpeed_ = 220.0f;
    float playerSoundRadius_ = 0.0f;
    float gunshotSoundTimer_ = 0.0f;
    float screenShakeTimer_ = 0.0f;
    float screenShakeIntensity_ = 0.0f;
    Vec2 aimDir_{1.0f, 0.0f};

    std::vector<Guard> guards_;
    std::vector<FallenBody> fallenBodies_;
};

}  // namespace neurostrike
