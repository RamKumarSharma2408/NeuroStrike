#include "ui/PuzzleRenderer.hpp"
#include "puzzle/ArithmeticPuzzle.hpp"
#include "puzzle/CipherPuzzle.hpp"
#include "puzzle/CircuitReroutePuzzle.hpp"
#include "puzzle/LogicGridPuzzle.hpp"
#include "puzzle/PatternSyncPuzzle.hpp"
#include "puzzle/WireMatchPuzzle.hpp"
#include "ui/BitmapFont.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace neurostrike {

namespace {

SDL_Color wirePalette(int colorId) {
    switch (colorId % 5) {
        case 0: return SDL_Color{235, 75, 75, 255};
        case 1: return SDL_Color{75, 195, 240, 255};
        case 2: return SDL_Color{245, 210, 60, 255};
        case 3: return SDL_Color{80, 220, 125, 255};
        default: return SDL_Color{205, 110, 235, 255};
    }
}

void renderWireMatch(SDL_Renderer* renderer, const WireMatchPuzzle& puzzle, const SDL_Rect& panel) {
    const int count = puzzle.wireCount();
    const int startY = panel.y + 105;
    const int spacingY = 52;

    for (int i = 0; i < count; ++i) {
        const int cy = startY + i * spacingY;
        const SDL_Color lCol = wirePalette(puzzle.leftColor(i));
        const SDL_Color rCol = wirePalette(puzzle.rightColor(i));

        SDL_Rect leftBox{panel.x + 60, cy - 16, 80, 32};
        SDL_SetRenderDrawColor(renderer, lCol.r, lCol.g, lCol.b, 255);
        SDL_RenderFillRect(renderer, &leftBox);
        if (puzzle.selectedLeft() == i) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDrawRect(renderer, &leftBox);
        }
        BitmapFont::drawText(renderer, std::to_string(i + 1), leftBox.x + 8, leftBox.y + 9, 2,
                             SDL_Color{15, 18, 22, 255});

        SDL_Rect rightBox{panel.x + 380, cy - 16, 80, 32};
        SDL_SetRenderDrawColor(renderer, rCol.r, rCol.g, rCol.b, 255);
        SDL_RenderFillRect(renderer, &rightBox);

        const int matchedR = puzzle.matchedRightForLeft(i);
        if (matchedR >= 0) {
            const int rCy = startY + matchedR * spacingY;
            SDL_SetRenderDrawColor(renderer, lCol.r, lCol.g, lCol.b, 255);
            SDL_RenderDrawLine(renderer, leftBox.x + leftBox.w, cy, rightBox.x, rCy);
            SDL_RenderDrawLine(renderer, leftBox.x + leftBox.w, cy + 1, rightBox.x, rCy + 1);
        }
    }
}

void renderCircuitReroute(SDL_Renderer* renderer, const CircuitReroutePuzzle& puzzle, const SDL_Rect& panel) {
    constexpr int kCell = 56;
    const int startX = panel.x + (panel.w - CircuitReroutePuzzle::kGridSize * kCell) / 2;
    const int startY = panel.y + 98;

    BitmapFont::drawText(renderer, "IN", startX - 30, startY + kCell + 20, 2, SDL_Color{80, 230, 140, 255});
    BitmapFont::drawText(renderer, "OUT", startX + CircuitReroutePuzzle::kGridSize * kCell + 8,
                         startY + 2 * kCell + 20, 2, SDL_Color{80, 230, 140, 255});

    for (int y = 0; y < CircuitReroutePuzzle::kGridSize; ++y) {
        for (int x = 0; x < CircuitReroutePuzzle::kGridSize; ++x) {
            SDL_Rect cell{startX + x * kCell + 2, startY + y * kCell + 2, kCell - 4, kCell - 4};
            SDL_SetRenderDrawColor(renderer, 34, 42, 54, 255);
            SDL_RenderFillRect(renderer, &cell);

            if (puzzle.cursorX() == x && puzzle.cursorY() == y) {
                SDL_SetRenderDrawColor(renderer, 255, 220, 90, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 75, 90, 110, 255);
            }
            SDL_RenderDrawRect(renderer, &cell);

            const int mask = puzzle.cellMask(x, y);
            const int cx = cell.x + cell.w / 2;
            const int cy = cell.y + cell.h / 2;
            SDL_SetRenderDrawColor(renderer, 95, 215, 250, 255);
            SDL_Rect hub{cx - 5, cy - 5, 10, 10};
            SDL_RenderFillRect(renderer, &hub);

            if (mask & CircuitReroutePuzzle::North) {
                SDL_Rect arm{cx - 4, cell.y, 8, cell.h / 2};
                SDL_RenderFillRect(renderer, &arm);
            }
            if (mask & CircuitReroutePuzzle::South) {
                SDL_Rect arm{cx - 4, cy, 8, cell.h / 2};
                SDL_RenderFillRect(renderer, &arm);
            }
            if (mask & CircuitReroutePuzzle::West) {
                SDL_Rect arm{cell.x, cy - 4, cell.w / 2, 8};
                SDL_RenderFillRect(renderer, &arm);
            }
            if (mask & CircuitReroutePuzzle::East) {
                SDL_Rect arm{cx, cy - 4, cell.w / 2, 8};
                SDL_RenderFillRect(renderer, &arm);
            }
        }
    }
}

void renderPatternSync(SDL_Renderer* renderer, const PatternSyncPuzzle& puzzle, const SDL_Rect& panel) {
    const int barX = panel.x + 40;
    const int barY = panel.y + 135;
    const int barW = panel.w - 80;
    const int barH = 38;

    SDL_Rect barBg{barX, barY, barW, barH};
    SDL_SetRenderDrawColor(renderer, 25, 30, 38, 255);
    SDL_RenderFillRect(renderer, &barBg);
    SDL_SetRenderDrawColor(renderer, 140, 155, 175, 255);
    SDL_RenderDrawRect(renderer, &barBg);

    const int zx = barX + static_cast<int>(std::lround(puzzle.zoneStart() * static_cast<float>(barW)));
    const int zw = static_cast<int>(std::lround((puzzle.zoneEnd() - puzzle.zoneStart()) * static_cast<float>(barW)));
    SDL_Rect zone{zx, barY + 2, std::max(4, zw), barH - 4};
    SDL_SetRenderDrawColor(renderer, 65, 210, 120, 220);
    SDL_RenderFillRect(renderer, &zone);

    const int cx = barX + static_cast<int>(std::lround(puzzle.cursorPos() * static_cast<float>(barW)));
    SDL_Rect marker{cx - 4, barY - 6, 8, barH + 12};
    SDL_SetRenderDrawColor(renderer, 255, 240, 120, 255);
    SDL_RenderFillRect(renderer, &marker);

    const std::string stats = "HITS: " + std::to_string(puzzle.hits()) + "/" +
                              std::to_string(puzzle.requiredHits()) +
                              "   MISSES: " + std::to_string(puzzle.mistakes()) + "/" +
                              std::to_string(puzzle.maxMistakes());
    BitmapFont::drawText(renderer, stats, barX, barY + 64, 2, SDL_Color{220, 230, 240, 255});
}

void renderTypedUpgrade(SDL_Renderer* renderer,
                        const std::string& prompt,
                        const std::string& typed,
                        const SDL_Rect& panel) {
    BitmapFont::drawText(renderer, prompt, panel.x + 28, panel.y + 108, 2, SDL_Color{240, 245, 255, 255});

    SDL_Rect inputBox{panel.x + 28, panel.y + 160, panel.w - 56, 44};
    SDL_SetRenderDrawColor(renderer, 14, 18, 24, 255);
    SDL_RenderFillRect(renderer, &inputBox);
    SDL_SetRenderDrawColor(renderer, 110, 200, 240, 255);
    SDL_RenderDrawRect(renderer, &inputBox);

    const std::string display = typed.empty() ? "_" : (typed + "_");
    BitmapFont::drawText(renderer, display, inputBox.x + 14, inputBox.y + 14, 2,
                         SDL_Color{120, 240, 165, 255});
}

void renderLogicGrid(SDL_Renderer* renderer, const LogicGridPuzzle& puzzle, const SDL_Rect& panel) {
    const auto& q = puzzle.currentQuestion();
    BitmapFont::drawText(renderer, q.clue1, panel.x + 24, panel.y + 92, 1, SDL_Color{205, 220, 235, 255});
    BitmapFont::drawText(renderer, q.clue2, panel.x + 24, panel.y + 112, 1, SDL_Color{205, 220, 235, 255});
    BitmapFont::drawText(renderer, q.question, panel.x + 24, panel.y + 140, 1, SDL_Color{255, 225, 110, 255});

    for (int i = 0; i < 4; ++i) {
        SDL_Rect btn{panel.x + 24, panel.y + 178 + i * 38, panel.w - 48, 32};
        SDL_SetRenderDrawColor(renderer, 34, 44, 58, 255);
        SDL_RenderFillRect(renderer, &btn);
        SDL_SetRenderDrawColor(renderer, 95, 175, 220, 255);
        SDL_RenderDrawRect(renderer, &btn);

        const std::string label = "[" + std::to_string(i + 1) + "] " + q.options[static_cast<size_t>(i)];
        BitmapFont::drawText(renderer, label, btn.x + 12, btn.y + 9, 2, SDL_Color{235, 242, 250, 255});
    }
}

}  // namespace

SDL_Rect PuzzleRenderer::panelRectFor(const Puzzle& puzzle, int viewW, int viewH) {
    int w = 520;
    int h = 360;
    switch (puzzle.type()) {
        case MissionPuzzleType::WireMatch:
            w = WireMatchPuzzle::kPanelW;
            h = WireMatchPuzzle::kPanelH;
            break;
        case MissionPuzzleType::CircuitReroute:
            w = CircuitReroutePuzzle::kPanelW;
            h = CircuitReroutePuzzle::kPanelH;
            break;
        case MissionPuzzleType::PatternSync:
            w = PatternSyncPuzzle::kPanelW;
            h = PatternSyncPuzzle::kPanelH;
            break;
        case MissionPuzzleType::Arithmetic:
            w = ArithmeticPuzzle::kPanelW;
            h = ArithmeticPuzzle::kPanelH;
            break;
        case MissionPuzzleType::Cipher:
            w = CipherPuzzle::kPanelW;
            h = CipherPuzzle::kPanelH;
            break;
        case MissionPuzzleType::LogicGrid:
            w = LogicGridPuzzle::kPanelW;
            h = LogicGridPuzzle::kPanelH;
            break;
    }
    return SDL_Rect{(viewW - w) / 2, (viewH - h) / 2, w, h};
}

void PuzzleRenderer::render(SDL_Renderer* renderer, const Puzzle& puzzle, int viewW, int viewH) {
    SDL_Rect dim{0, 0, viewW, viewH};
    SDL_SetRenderDrawColor(renderer, 8, 10, 14, 185);
    SDL_RenderFillRect(renderer, &dim);

    const SDL_Rect panel = panelRectFor(puzzle, viewW, viewH);
    SDL_SetRenderDrawColor(renderer, 20, 25, 34, 245);
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, 95, 200, 235, 255);
    SDL_RenderDrawRect(renderer, &panel);

    BitmapFont::drawText(renderer, puzzle.title(), panel.x + 20, panel.y + 18, 2,
                         SDL_Color{120, 230, 255, 255});

    char timerBuf[32];
    std::snprintf(timerBuf, sizeof(timerBuf), "%.1FS", puzzle.remainingTime());
    BitmapFont::drawText(renderer, timerBuf, panel.x + panel.w - 95, panel.y + 18, 2,
                         SDL_Color{255, 210, 90, 255});

    const float ratio = (puzzle.totalTime() > 0.0f)
                            ? std::clamp(puzzle.remainingTime() / puzzle.totalTime(), 0.0f, 1.0f)
                            : 0.0f;
    SDL_Rect tBg{panel.x + 20, panel.y + 42, panel.w - 40, 8};
    SDL_SetRenderDrawColor(renderer, 40, 48, 60, 255);
    SDL_RenderFillRect(renderer, &tBg);
    SDL_Rect tFill{tBg.x, tBg.y, static_cast<int>(std::lround(static_cast<float>(tBg.w) * ratio)), 8};
    SDL_SetRenderDrawColor(renderer, ratio > 0.3f ? 80 : 235, ratio > 0.3f ? 210 : 75, 110, 255);
    SDL_RenderFillRect(renderer, &tFill);

    BitmapFont::drawText(renderer, puzzle.instructions(), panel.x + 20, panel.y + 60, 1,
                         SDL_Color{200, 212, 225, 255});
    BitmapFont::drawText(renderer, "ESC: PAUSE (TIMER SAVED)", panel.x + 20, panel.y + panel.h - 24, 1,
                         SDL_Color{150, 165, 180, 255});

    switch (puzzle.type()) {
        case MissionPuzzleType::WireMatch:
            renderWireMatch(renderer, static_cast<const WireMatchPuzzle&>(puzzle), panel);
            break;
        case MissionPuzzleType::CircuitReroute:
            renderCircuitReroute(renderer, static_cast<const CircuitReroutePuzzle&>(puzzle), panel);
            break;
        case MissionPuzzleType::PatternSync:
            renderPatternSync(renderer, static_cast<const PatternSyncPuzzle&>(puzzle), panel);
            break;
        case MissionPuzzleType::Arithmetic: {
            const auto& ap = static_cast<const ArithmeticPuzzle&>(puzzle);
            renderTypedUpgrade(renderer, ap.prompt(), ap.typedAnswer(), panel);
            break;
        }
        case MissionPuzzleType::Cipher: {
            const auto& cp = static_cast<const CipherPuzzle&>(puzzle);
            renderTypedUpgrade(renderer, cp.prompt(), cp.typedAnswer(), panel);
            break;
        }
        case MissionPuzzleType::LogicGrid:
            renderLogicGrid(renderer, static_cast<const LogicGridPuzzle&>(puzzle), panel);
            break;
    }
}

}  // namespace neurostrike
