#pragma once

#include "puzzle/Puzzle.hpp"

#include <SDL.h>

namespace neurostrike {

/**
 * Renders any active mission Puzzle centered in the viewport, keeping rendering
 * strictly separated from puzzle answer-checking logic.
 */
class PuzzleRenderer {
public:
    static SDL_Rect panelRectFor(const Puzzle& puzzle, int viewW, int viewH);
    static void render(SDL_Renderer* renderer, const Puzzle& puzzle, int viewW, int viewH);
};

}  // namespace neurostrike
