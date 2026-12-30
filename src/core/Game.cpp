#include "core/Game.hpp"

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace neurostrike {

namespace {

std::string resolveLevelPath(const std::string& requested) {
    if (std::filesystem::exists(requested)) {
        return requested;
    }
#ifdef NEUROSTRIKE_SOURCE_DATA_DIR
    std::filesystem::path fallback =
        std::filesystem::path(NEUROSTRIKE_SOURCE_DATA_DIR) / "levels" / "level1.json";
    if (std::filesystem::exists(fallback)) {
        return fallback.string();
    }
#endif
    return requested;
}

}  // namespace

bool Game::init(const std::string& levelPath, std::string& outError) {
    const std::string resolvedPath = resolveLevelPath(levelPath);
    if (!tileMap_.loadFromFile(resolvedPath, outError)) {
        return false;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        outError = std::string("SDL_Init failed: ") + SDL_GetError();
        return false;
    }
    sdlInitialized_ = true;

    const int winW = tileMap_.width() * tileMap_.tileSize();
    const int winH = tileMap_.height() * tileMap_.tileSize();

    window_.reset(SDL_CreateWindow(
        "NeuroStrike - Milestone 1",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        winW,
        winH,
        SDL_WINDOW_SHOWN));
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

    const float ts = static_cast<float>(tileMap_.tileSize());
    playerRect_.w = ts * 0.6f;
    playerRect_.h = ts * 0.6f;
    playerRect_.x = static_cast<float>(tileMap_.spawnTileX()) * ts + (ts - playerRect_.w) * 0.5f;
    playerRect_.y = static_cast<float>(tileMap_.spawnTileY()) * ts + (ts - playerRect_.h) * 0.5f;

    running_ = true;
    return true;
}

void Game::run() {
    Uint64 lastCounter = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running_) {
        const Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(static_cast<double>(now - lastCounter) / freq);
        lastCounter = now;

        // Clamp dt to avoid huge jumps when dragging the window or debugging.
        dt = std::min(dt, 0.05f);

        handleEvents();
        update(dt);
        render();
    }

    renderer_.reset();
    window_.reset();
    if (sdlInitialized_) {
        SDL_Quit();
        sdlInitialized_ = false;
    }
}

void Game::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running_ = false;
        } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
            running_ = false;
        }
    }
}

void Game::update(float dt) {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    float moveX = 0.0f;
    float moveY = 0.0f;

    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) moveY -= 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) moveY += 1.0f;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) moveX -= 1.0f;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) moveX += 1.0f;

    // Normalize diagonal movement so diagonal speed matches cardinal speed.
    if (moveX != 0.0f && moveY != 0.0f) {
        const float invSqrt2 = 0.70710678f;
        moveX *= invSqrt2;
        moveY *= invSqrt2;
    }

    const float dx = moveX * playerSpeed_ * dt;
    const float dy = moveY * playerSpeed_ * dt;
    const NS_TileGrid grid = tileMap_.gridView();
    playerRect_ = ns_move_with_wall_slide(&grid, playerRect_, dx, dy);
}

void Game::render() {
    SDL_SetRenderDrawColor(renderer_.get(), 18, 22, 28, 255);
    SDL_RenderClear(renderer_.get());

    const int ts = tileMap_.tileSize();
    for (int ty = 0; ty < tileMap_.height(); ++ty) {
        for (int tx = 0; tx < tileMap_.width(); ++tx) {
            SDL_Rect tileRect{tx * ts, ty * ts, ts, ts};
            if (tileMap_.tileAt(tx, ty) != 0) {
                SDL_SetRenderDrawColor(renderer_.get(), 68, 76, 92, 255);
                SDL_RenderFillRect(renderer_.get(), &tileRect);
                SDL_SetRenderDrawColor(renderer_.get(), 46, 52, 64, 255);
                SDL_RenderDrawRect(renderer_.get(), &tileRect);
            } else {
                SDL_SetRenderDrawColor(renderer_.get(), 28, 33, 42, 255);
                SDL_RenderFillRect(renderer_.get(), &tileRect);
                SDL_SetRenderDrawColor(renderer_.get(), 36, 42, 54, 255);
                SDL_RenderDrawRect(renderer_.get(), &tileRect);
            }
        }
    }

    // Placeholder player operative rectangle
    SDL_Rect playerDraw{
        static_cast<int>(std::lround(playerRect_.x)),
        static_cast<int>(std::lround(playerRect_.y)),
        static_cast<int>(std::lround(playerRect_.w)),
        static_cast<int>(std::lround(playerRect_.h))
    };
    SDL_SetRenderDrawColor(renderer_.get(), 64, 214, 152, 255);
    SDL_RenderFillRect(renderer_.get(), &playerDraw);

    SDL_RenderPresent(renderer_.get());
}

}  // namespace neurostrike
