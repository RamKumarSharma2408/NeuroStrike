#include "ui/MenuRenderer.hpp"
#include "ui/BitmapFont.hpp"
#include <array>
#include <cmath>

namespace neurostrike {

namespace {

void drawButton(SDL_Renderer* renderer,
                const SDL_Rect& rect,
                const std::string& label,
                bool selected,
                bool enabled) {
    if (!enabled) {
        SDL_SetRenderDrawColor(renderer, 24, 28, 34, 220);
    } else if (selected) {
        SDL_SetRenderDrawColor(renderer, 42, 92, 118, 245);
    } else {
        SDL_SetRenderDrawColor(renderer, 28, 36, 48, 235);
    }
    SDL_RenderFillRect(renderer, &rect);

    if (!enabled) {
        SDL_SetRenderDrawColor(renderer, 70, 75, 85, 180);
    } else if (selected) {
        SDL_SetRenderDrawColor(renderer, 110, 225, 255, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 95, 135, 165, 220);
    }
    SDL_RenderDrawRect(renderer, &rect);

    const int textW = BitmapFont::textWidth(label, 2);
    const int tx = rect.x + (rect.w - textW) / 2;
    const int ty = rect.y + (rect.h - 14) / 2;
    const SDL_Color textCol = enabled
                                  ? (selected ? SDL_Color{255, 255, 255, 255}
                                              : SDL_Color{210, 225, 240, 255})
                                  : SDL_Color{105, 112, 125, 200};
    BitmapFont::drawText(renderer, label, tx, ty, 2, textCol);
}

}  // namespace

std::vector<SDL_Rect> MenuRenderer::buttonRects(int itemCount, int viewW, int viewH) {
    std::vector<SDL_Rect> rects;
    constexpr int kBtnW = 280;
    constexpr int kBtnH = 48;
    constexpr int kGap = 16;
    const int totalH = itemCount * kBtnH + (itemCount - 1) * kGap;
    const int startY = (viewH - totalH) / 2 + 30;
    const int startX = (viewW - kBtnW) / 2;

    for (int i = 0; i < itemCount; ++i) {
        rects.push_back(SDL_Rect{startX, startY + i * (kBtnH + kGap), kBtnW, kBtnH});
    }
    return rects;
}

int MenuRenderer::hitTestButton(int mouseX, int mouseY, int itemCount, int viewW, int viewH) {
    const auto rects = buttonRects(itemCount, viewW, viewH);
    for (size_t i = 0; i < rects.size(); ++i) {
        const SDL_Rect& r = rects[i];
        if (mouseX >= r.x && mouseX <= r.x + r.w && mouseY >= r.y && mouseY <= r.y + r.h) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void MenuRenderer::renderMainMenu(SDL_Renderer* renderer,
                                  int viewW,
                                  int viewH,
                                  int selectedIdx,
                                  bool hasSave,
                                  int saveSlot,
                                  int difficulty,
                                  int coins,
                                  int equippedSkin,
                                  int equippedKnife,
                                  int totalStars) {
    SDL_SetRenderDrawColor(renderer, 14, 18, 24, 255);
    SDL_RenderClear(renderer);

    // Subtle tactical grid menu art
    SDL_SetRenderDrawColor(renderer, 22, 30, 42, 180);
    for (int x = 0; x < viewW; x += 48) {
        SDL_RenderDrawLine(renderer, x, 0, x, viewH);
    }
    for (int y = 0; y < viewH; y += 48) {
        SDL_RenderDrawLine(renderer, 0, y, viewW, y);
    }
    SDL_Rect frame{24, 24, viewW - 48, viewH - 48};
    SDL_SetRenderDrawColor(renderer, 55, 130, 160, 140);
    SDL_RenderDrawRect(renderer, &frame);

    const std::string title = "NEUROSTRIKE";
    const int titleW = BitmapFont::textWidth(title, 5);
    BitmapFont::drawText(renderer, title, (viewW - titleW) / 2, viewH / 2 - 210, 5,
                         SDL_Color{85, 220, 175, 255});

    const std::string sub = "OPERATION BLACKOUT  |  STEALTH  |  COMBAT  |  PUZZLES";
    const int subW = BitmapFont::textWidth(sub, 1);
    BitmapFont::drawText(renderer, sub, (viewW - subW) / 2, viewH / 2 - 155, 1,
                         SDL_Color{155, 185, 210, 255});

    const char* diffNames[3] = {"RECRUIT", "OPERATIVE", "GHOST"};
    const auto rects = buttonRects(5, viewW, viewH);
    drawButton(renderer, rects[0], "NEW GAME", selectedIdx == 0, true);
    drawButton(renderer, rects[1], "CONTINUE", selectedIdx == 1, hasSave);
    drawButton(renderer, rects[2], "SAVE SLOT: " + std::to_string(saveSlot), selectedIdx == 2, true);
    drawButton(renderer, rects[3], std::string("MODE: ") + diffNames[difficulty % 3], selectedIdx == 3, true);
    drawButton(renderer, rects[4], "QUIT", selectedIdx == 4, true);

    const std::string hint = "ARROWS/MOUSE TO SELECT   ENTER/CLICK TO CONFIRM";
    const int hintW = BitmapFont::textWidth(hint, 1);
    BitmapFont::drawText(renderer, hint, (viewW - hintW) / 2, viewH - 42, 1,
                         SDL_Color{130, 145, 165, 255});

    const std::string ver = "BUILD V2.2 - OVERHAUL (BRANCH V2)";
    BitmapFont::drawText(renderer, ver, 36, viewH - 42, 1,
                         SDL_Color{95, 200, 165, 230});

    const char* skinNames[3] = {"SUIT", "SHADOW", "ARCTIC"};
    const char* knifeNames[3] = {"BLADE", "PLASMA", "KATANA"};
    const std::string armory = "COINS: " + std::to_string(coins) +
                               "  |  STARS: " + std::to_string(totalStars) + "/15" +
                               "  |  [1] SKIN: " + skinNames[equippedSkin % 3] +
                               "  |  [2] KNIFE: " + knifeNames[equippedKnife % 3];
    const int armW = BitmapFont::textWidth(armory, 1);
    BitmapFont::drawText(renderer, armory, (viewW - armW) / 2, 38, 1,
                         SDL_Color{255, 215, 110, 240});
}

void MenuRenderer::renderPauseMenu(SDL_Renderer* renderer,
                                   int viewW,
                                   int viewH,
                                   int selectedIdx,
                                   int sfxVolume,
                                   int musicVolume,
                                   bool fullscreen) {
    SDL_Rect dim{0, 0, viewW, viewH};
    SDL_SetRenderDrawColor(renderer, 8, 10, 14, 190);
    SDL_RenderFillRect(renderer, &dim);

    const std::string title = "PAUSED";
    const int titleW = BitmapFont::textWidth(title, 4);
    BitmapFont::drawText(renderer, title, (viewW - titleW) / 2, viewH / 2 - 220, 4,
                         SDL_Color{120, 225, 255, 255});

    const auto rects = buttonRects(7, viewW, viewH);
    drawButton(renderer, rects[0], "RESUME", selectedIdx == 0, true);
    drawButton(renderer, rects[1], "RESTART LEVEL", selectedIdx == 1, true);
    drawButton(renderer, rects[2], "SFX VOL: " + std::to_string(sfxVolume) + "%", selectedIdx == 2, true);
    drawButton(renderer, rects[3], "MUSIC VOL: " + std::to_string(musicVolume) + "%", selectedIdx == 3, true);
    drawButton(renderer, rects[4], std::string("FULLSCREEN: ") + (fullscreen ? "ON" : "OFF"), selectedIdx == 4, true);
    drawButton(renderer, rects[5], "MAIN MENU", selectedIdx == 5, true);
    drawButton(renderer, rects[6], "QUIT", selectedIdx == 6, true);

    const std::string hint = "LEFT/RIGHT OR CLICK TO ADJUST SETTINGS   F11: FULLSCREEN";
    const int hintW = BitmapFont::textWidth(hint, 1);
    BitmapFont::drawText(renderer, hint, (viewW - hintW) / 2, viewH - 36, 1,
                         SDL_Color{140, 160, 180, 255});
}

void MenuRenderer::renderLevelComplete(SDL_Renderer* renderer,
                                       int viewW,
                                       int viewH,
                                       int completedLevel,
                                       bool isCampaignEnd,
                                       char rank,
                                       float elapsedSec,
                                       int detections,
                                       int stars,
                                       float animClock) {
    SDL_Rect dim{0, 0, viewW, viewH};
    SDL_SetRenderDrawColor(renderer, 8, 14, 12, 205);
    SDL_RenderFillRect(renderer, &dim);

    const std::string title = isCampaignEnd ? "MISSION ACCOMPLISHED!" : "SECTOR CLEARED!";
    const int titleW = BitmapFont::textWidth(title, 3);
    BitmapFont::drawText(renderer, title, (viewW - titleW) / 2, viewH / 2 - 165, 3,
                         SDL_Color{85, 235, 145, 255});

    // Animated 5-point victory stars
    for (int s = 0; s < 3; ++s) {
        const bool earned = (s < stars);
        const float delay = static_cast<float>(s) * 0.25f;
        const float pop = earned ? std::min(1.15f, std::max(0.25f, (animClock - delay) * 3.0f)) : 0.8f;
        const float scale = (pop > 1.0f) ? (1.0f + (1.15f - pop) * 0.8f) : pop;
        const float cx = static_cast<float>(viewW) * 0.5f + static_cast<float>(s - 1) * 56.0f;
        const float cy = static_cast<float>(viewH) * 0.5f - 115.0f;
        const float outerR = 18.0f * scale;
        const float innerR = 8.0f * scale;
        const SDL_Color starCol = earned ? SDL_Color{255, 215, 65, 255} : SDL_Color{55, 65, 75, 180};
        std::array<SDL_Vertex, 30> verts{};
        const SDL_FPoint center{cx, cy};
        for (int i = 0; i < 10; ++i) {
            const float a0 = -1.5707963f + static_cast<float>(i) * 0.6283185f;
            const float a1 = -1.5707963f + static_cast<float>(i + 1) * 0.6283185f;
            const float r0 = (i % 2 == 0) ? outerR : innerR;
            const float r1 = ((i + 1) % 2 == 0) ? outerR : innerR;
            verts[static_cast<size_t>(i) * 3 + 0] = SDL_Vertex{center, starCol, {0, 0}};
            verts[static_cast<size_t>(i) * 3 + 1] = SDL_Vertex{SDL_FPoint{cx + std::cos(a0) * r0, cy + std::sin(a0) * r0}, starCol, {0, 0}};
            verts[static_cast<size_t>(i) * 3 + 2] = SDL_Vertex{SDL_FPoint{cx + std::cos(a1) * r1, cy + std::sin(a1) * r1}, starCol, {0, 0}};
        }
        SDL_RenderGeometry(renderer, nullptr, verts.data(), 30, nullptr, 0);
    }

    const std::string msg = isCampaignEnd
                                ? "NETWORK RESTORED. PROGRESS SAVED."
                                : ("MISSION " + std::to_string(completedLevel) + " COMPLETE. PROGRESS SAVED.");
    const int msgW = BitmapFont::textWidth(msg, 2);
    BitmapFont::drawText(renderer, msg, (viewW - msgW) / 2, viewH / 2 - 75, 2,
                         SDL_Color{215, 235, 225, 255});

    const std::string stats = "RANK: " + std::string(1, rank) +
                              "   TIME: " + std::to_string(static_cast<int>(elapsedSec)) + "S" +
                              "   ALERTS: " + std::to_string(detections);
    const int sw = BitmapFont::textWidth(stats, 2);
    BitmapFont::drawText(renderer, stats, (viewW - sw) / 2, viewH / 2 - 38, 2,
                         SDL_Color{255, 225, 110, 255});

    const auto rects = buttonRects(1, viewW, viewH);
    drawButton(renderer, rects[0], isCampaignEnd ? "MAIN MENU" : "NEXT LEVEL", true, true);
}

void MenuRenderer::renderBriefing(SDL_Renderer* renderer,
                                  int viewW,
                                  int viewH,
                                  const std::string& levelName,
                                  const std::string& briefingText) {
    SDL_SetRenderDrawColor(renderer, 12, 16, 22, 255);
    SDL_RenderClear(renderer);

    const int titleW = BitmapFont::textWidth(levelName, 3);
    BitmapFont::drawText(renderer, levelName, (viewW - titleW) / 2, viewH / 2 - 140, 3,
                         SDL_Color{105, 225, 255, 255});

    // Word-wrap briefing text at ~56 chars per line
    std::vector<std::string> lines;
    std::string cur;
    for (size_t i = 0; i < briefingText.size(); ++i) {
        cur.push_back(briefingText[i]);
        if (cur.size() >= 54 && briefingText[i] == ' ') {
            lines.push_back(cur);
            cur.clear();
        }
    }
    if (!cur.empty()) lines.push_back(cur);

    int y = viewH / 2 - 60;
    for (const auto& line : lines) {
        const int lw = BitmapFont::textWidth(line, 2);
        BitmapFont::drawText(renderer, line, (viewW - lw) / 2, y, 2, SDL_Color{215, 228, 240, 255});
        y += 28;
    }

    const auto rects = buttonRects(1, viewW, viewH);
    drawButton(renderer, rects[0], "DEPLOY", true, true);
}

}  // namespace neurostrike
