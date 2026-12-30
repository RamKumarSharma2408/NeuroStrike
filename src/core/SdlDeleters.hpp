#pragma once

#include <SDL.h>
#include <memory>

namespace neurostrike {

struct SdlWindowDeleter {
    void operator()(SDL_Window* window) const noexcept {
        if (window != nullptr) {
            SDL_DestroyWindow(window);
        }
    }
};

struct SdlRendererDeleter {
    void operator()(SDL_Renderer* renderer) const noexcept {
        if (renderer != nullptr) {
            SDL_DestroyRenderer(renderer);
        }
    }
};

using WindowPtr = std::unique_ptr<SDL_Window, SdlWindowDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, SdlRendererDeleter>;

}  // namespace neurostrike
