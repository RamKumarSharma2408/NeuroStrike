#pragma once

#include "ai/Guard.hpp"
#include "combat/CombatSystem.hpp"
#include "core/AssetManager.hpp"
#include "core/Camera.hpp"
#include "core/GameStateManager.hpp"
#include "core/SdlDeleters.hpp"
#include "persistence/SaveManager.hpp"
#include "puzzle/MissionPuzzleFactory.hpp"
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

/**
 * Owns the SDL window, renderer, camera, 60 FPS loop, menus, stealth AI, combat, puzzles, and saves.
 */
class Game {
public:
    bool init(const std::string& levelPath, std::string& outError);
    void run();

private:
    bool loadLevel(int levelNum, std::string& outError);
    void resetLevel();
    void startNewGame();
    void continueGame();

    void handleEvents();
    void handleMenuEvent(const SDL_Event& event);
    void handlePuzzleEvent(const SDL_Event& event, Puzzle& activePuzzle);
    void activateMenuSelection();

    void tryInteract();
    int findNearbyInteractable() const;
    int findNearbyUpgradeStation() const;
    void countObjectives(int& outSolved, int& outTotal) const;
    bool allObjectivesComplete() const;

    void update(float dt);
    void render();
    void renderVisionCone(const Guard& guard, float camX, float camY);
    void renderInteractables(float camX, float camY);
    void renderExtraction(float camX, float camY);
    void renderHud();
    void renderDeathOverlay();
    void renderDebugOverlay(float camX, float camY);

    bool running_ = false;
    bool sdlInitialized_ = false;
    bool debugOverlay_ = false;
    bool hasSaveFile_ = false;

    bool wasInCombat_ = false;
    int currentLevel_ = 1;
    int menuSelection_ = 0;

    WindowPtr window_;
    RendererPtr renderer_;
    AssetManager assets_;
    Camera camera_{1280, 720};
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

    NS_RectF playerRect_{0.0f, 0.0f, 28.0f, 28.0f};
    float playerSpeed_ = 220.0f;
    float playerSoundRadius_ = 0.0f;
    float gunshotSoundTimer_ = 0.0f;
    float screenShakeTimer_ = 0.0f;
    float screenShakeIntensity_ = 0.0f;
    Vec2 aimDir_{1.0f, 0.0f};

    std::vector<Guard> guards_;
};

}  // namespace neurostrike
