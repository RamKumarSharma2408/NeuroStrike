#pragma once

#include "core/GameStateManager.hpp"

#include <SDL.h>
#include <string>
#include <vector>

namespace neurostrike {

/**
 * Renders Main Menu, Pause Menu (with volume settings), and Level/Campaign Complete overlays
 * and resolves button hit-testing.
 */
class MenuRenderer {
public:
    static std::vector<SDL_Rect> buttonRects(int itemCount, int viewW, int viewH);
    static int hitTestButton(int mouseX, int mouseY, int itemCount, int viewW, int viewH);

    static void renderMainMenu(SDL_Renderer* renderer,
                               int viewW,
                               int viewH,
                               int selectedIdx,
                               bool hasSave,
                               int saveSlot,
                               int difficulty,
                               int coins = 0,
                               int equippedSkin = 0,
                               int equippedKnife = 0,
                               int totalStars = 0);

    static void renderPauseMenu(SDL_Renderer* renderer,
                                int viewW,
                                int viewH,
                                int selectedIdx,
                                int sfxVolume,
                                int musicVolume,
                                bool fullscreen);

    static void renderLevelComplete(SDL_Renderer* renderer,
                                    int viewW,
                                    int viewH,
                                    int completedLevel,
                                    bool isCampaignEnd,
                                    char rank,
                                    float elapsedSec,
                                    int detections,
                                    int stars = 3,
                                    float animClock = 1.0f);

    static void renderBriefing(SDL_Renderer* renderer,
                               int viewW,
                               int viewH,
                               const std::string& levelName,
                               const std::string& briefingText);
};

}  // namespace neurostrike
