#include "core/Game.hpp"
#include "ai/los.h"

#include <SDL.h>
#include <algorithm>
#include <array>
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

SDL_Color colorForAlertState(AlertState state) {
    switch (state) {
        case AlertState::Idle:
            return SDL_Color{70, 195, 235, 255};
        case AlertState::Suspicious:
            return SDL_Color{245, 210, 60, 255};
        case AlertState::Alert:
            return SDL_Color{245, 130, 40, 255};
        case AlertState::Combat:
            return SDL_Color{235, 60, 60, 255};
    }
    return SDL_Color{70, 195, 235, 255};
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

    const int worldW = tileMap_.width() * tileMap_.tileSize();
    const int worldH = tileMap_.height() * tileMap_.tileSize();
    const int winW = std::min(1280, worldW);
    const int winH = std::min(720, worldH);
    camera_ = Camera{winW, winH};

    window_.reset(SDL_CreateWindow(
        "NeuroStrike - Milestone 2 (Stealth AI)",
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
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);

    const float ts = static_cast<float>(tileMap_.tileSize());
    playerRect_.w = ts * 0.58f;
    playerRect_.h = ts * 0.58f;
    playerRect_.x = static_cast<float>(tileMap_.spawnTileX()) * ts + (ts - playerRect_.w) * 0.5f;
    playerRect_.y = static_cast<float>(tileMap_.spawnTileY()) * ts + (ts - playerRect_.h) * 0.5f;

    guards_.clear();
    for (const auto& spawn : tileMap_.guardSpawns()) {
        Guard guard;
        guard.init(spawn, tileMap_.tileSize());
        guards_.push_back(std::move(guard));
    }

    camera_.follow(playerRect_.x + playerRect_.w * 0.5f,
                   playerRect_.y + playerRect_.h * 0.5f,
                   worldW,
                   worldH);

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
        } else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                running_ = false;
            } else if (event.key.keysym.sym == SDLK_F1 && event.key.repeat == 0) {
                debugOverlay_ = !debugOverlay_;
            }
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

    const bool isMoving = (moveX != 0.0f || moveY != 0.0f);
    if (moveX != 0.0f && moveY != 0.0f) {
        constexpr float invSqrt2 = 0.70710678f;
        moveX *= invSqrt2;
        moveY *= invSqrt2;
    }

    const float dx = moveX * playerSpeed_ * dt;
    const float dy = moveY * playerSpeed_ * dt;
    const NS_TileGrid grid = tileMap_.gridView();
    playerRect_ = ns_move_with_wall_slide(&grid, playerRect_, dx, dy);

    // Moving emits footsteps; standing still is silent.
    playerSoundRadius_ = isMoving ? 155.0f : 0.0f;

    const Vec2 playerCenter{playerRect_.x + playerRect_.w * 0.5f,
                            playerRect_.y + playerRect_.h * 0.5f};

    for (auto& guard : guards_) {
        guard.update(dt, grid, playerCenter, playerSoundRadius_);
    }

    const int worldW = tileMap_.width() * tileMap_.tileSize();
    const int worldH = tileMap_.height() * tileMap_.tileSize();
    camera_.follow(playerCenter.x, playerCenter.y, worldW, worldH);
}

void Game::render() {
    SDL_SetRenderDrawColor(renderer_.get(), 18, 22, 28, 255);
    SDL_RenderClear(renderer_.get());

    const int ts = tileMap_.tileSize();
    const float camX = camera_.x();
    const float camY = camera_.y();

    const int startTx = std::max(0, static_cast<int>(std::floor(camX / static_cast<float>(ts))));
    const int endTx = std::min(tileMap_.width() - 1,
                               static_cast<int>(std::floor((camX + static_cast<float>(camera_.viewWidth())) /
                                                           static_cast<float>(ts))));
    const int startTy = std::max(0, static_cast<int>(std::floor(camY / static_cast<float>(ts))));
    const int endTy = std::min(tileMap_.height() - 1,
                               static_cast<int>(std::floor((camY + static_cast<float>(camera_.viewHeight())) /
                                                           static_cast<float>(ts))));

    for (int ty = startTy; ty <= endTy; ++ty) {
        for (int tx = startTx; tx <= endTx; ++tx) {
            SDL_Rect tileRect{
                static_cast<int>(std::lround(static_cast<float>(tx * ts) - camX)),
                static_cast<int>(std::lround(static_cast<float>(ty * ts) - camY)),
                ts,
                ts
            };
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

    for (const auto& guard : guards_) {
        renderVisionCone(guard);
    }

    if (debugOverlay_) {
        renderDebugOverlay();
    }

    for (const auto& guard : guards_) {
        const NS_RectF gr = guard.rect();
        const SDL_Color col = colorForAlertState(guard.alertState());
        SDL_Rect guardDraw{
            static_cast<int>(std::lround(gr.x - camX)),
            static_cast<int>(std::lround(gr.y - camY)),
            static_cast<int>(std::lround(gr.w)),
            static_cast<int>(std::lround(gr.h))
        };
        SDL_SetRenderDrawColor(renderer_.get(), col.r, col.g, col.b, 255);
        SDL_RenderFillRect(renderer_.get(), &guardDraw);

        // Facing indicator line
        const Vec2 gc = guard.center();
        const float sx = gc.x - camX;
        const float sy = gc.y - camY;
        SDL_SetRenderDrawColor(renderer_.get(), 255, 255, 255, 220);
        SDL_RenderDrawLineF(renderer_.get(),
                            sx,
                            sy,
                            sx + std::cos(guard.facingRad()) * 18.0f,
                            sy + std::sin(guard.facingRad()) * 18.0f);
    }

    SDL_Rect playerDraw{
        static_cast<int>(std::lround(playerRect_.x - camX)),
        static_cast<int>(std::lround(playerRect_.y - camY)),
        static_cast<int>(std::lround(playerRect_.w)),
        static_cast<int>(std::lround(playerRect_.h))
    };
    SDL_SetRenderDrawColor(renderer_.get(), 64, 214, 152, 255);
    SDL_RenderFillRect(renderer_.get(), &playerDraw);

    renderAlertMeter();

    SDL_RenderPresent(renderer_.get());
}

void Game::renderVisionCone(const Guard& guard) {
    constexpr int kRayCount = 32;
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
    const SDL_Color fillCol{col.r, col.g, col.b, 70};

    const float camX = camera_.x();
    const float camY = camera_.y();

    std::array<SDL_Vertex, (kRayCount - 1) * 3> verts{};
    const SDL_FPoint originScreen{origin.x - camX, origin.y - camY};

    for (int i = 0; i < kRayCount - 1; ++i) {
        const size_t base = static_cast<size_t>(i) * 3;
        verts[base + 0] = SDL_Vertex{originScreen, fillCol, {0.0f, 0.0f}};
        verts[base + 1] = SDL_Vertex{SDL_FPoint{pts[i].x - camX, pts[i].y - camY}, fillCol, {0.0f, 0.0f}};
        verts[base + 2] = SDL_Vertex{SDL_FPoint{pts[i + 1].x - camX, pts[i + 1].y - camY}, fillCol, {0.0f, 0.0f}};
    }

    SDL_RenderGeometry(renderer_.get(), nullptr, verts.data(), static_cast<int>(verts.size()), nullptr, 0);
}

void Game::renderAlertMeter() {
    float maxAlert = 0.0f;
    AlertState maxState = AlertState::Idle;
    for (const auto& guard : guards_) {
        if (guard.alertLevel() >= maxAlert) {
            maxAlert = guard.alertLevel();
            maxState = guard.alertState();
        }
    }

    const SDL_Color col = colorForAlertState(maxState);
    constexpr int kBarX = 16;
    constexpr int kBarY = 16;
    constexpr int kBarW = 220;
    constexpr int kBarH = 18;

    SDL_Rect bg{kBarX - 2, kBarY - 2, kBarW + 4, kBarH + 4};
    SDL_SetRenderDrawColor(renderer_.get(), 12, 14, 18, 210);
    SDL_RenderFillRect(renderer_.get(), &bg);

    SDL_Rect border{kBarX - 2, kBarY - 2, kBarW + 4, kBarH + 4};
    SDL_SetRenderDrawColor(renderer_.get(), 180, 190, 205, 220);
    SDL_RenderDrawRect(renderer_.get(), &border);

    const int fillW = static_cast<int>(std::lround(static_cast<float>(kBarW) * std::clamp(maxAlert, 0.0f, 1.0f)));
    if (fillW > 0) {
        SDL_Rect fill{kBarX, kBarY, fillW, kBarH};
        SDL_SetRenderDrawColor(renderer_.get(), col.r, col.g, col.b, 240);
        SDL_RenderFillRect(renderer_.get(), &fill);
    }

    // State indicator pip next to the meter
    SDL_Rect pip{kBarX + kBarW + 10, kBarY, kBarH, kBarH};
    SDL_SetRenderDrawColor(renderer_.get(), col.r, col.g, col.b, 255);
    SDL_RenderFillRect(renderer_.get(), &pip);
}

void Game::renderDebugOverlay() {
    const float camX = camera_.x();
    const float camY = camera_.y();

    // Player sound radius
    if (playerSoundRadius_ > 0.0f) {
        SDL_SetRenderDrawColor(renderer_.get(), 100, 230, 255, 180);
        drawCircleOutline(renderer_.get(),
                          playerRect_.x + playerRect_.w * 0.5f - camX,
                          playerRect_.y + playerRect_.h * 0.5f - camY,
                          playerSoundRadius_,
                          36);
    }

    // Guard A* paths
    for (const auto& guard : guards_) {
        const auto& path = guard.currentPath();
        if (path.empty()) {
            continue;
        }
        SDL_SetRenderDrawColor(renderer_.get(), 255, 220, 90, 200);
        Vec2 prev = guard.center();
        for (const Vec2& wp : path) {
            SDL_RenderDrawLineF(renderer_.get(),
                                prev.x - camX,
                                prev.y - camY,
                                wp.x - camX,
                                wp.y - camY);
            SDL_Rect dot{
                static_cast<int>(std::lround(wp.x - camX)) - 3,
                static_cast<int>(std::lround(wp.y - camY)) - 3,
                6,
                6
            };
            SDL_RenderFillRect(renderer_.get(), &dot);
            prev = wp;
        }
    }
}

}  // namespace neurostrike
