#pragma once

#include "core/SdlDeleters.hpp"
#include "world/TileMap.hpp"

#include <string>

namespace neurostrike {

/**
 * Owns the SDL window, renderer, main 60 FPS game loop, and Milestone 1 player state.
 */
class Game {
public:
    bool init(const std::string& levelPath, std::string& outError);
    void run();

private:
    void handleEvents();
    void update(float dt);
    void render();

    bool running_ = false;
    bool sdlInitialized_ = false;

    WindowPtr window_;
    RendererPtr renderer_;
    TileMap tileMap_;

    NS_RectF playerRect_{0.0f, 0.0f, 28.0f, 28.0f};
    float playerSpeed_ = 220.0f;  // pixels per second
};

}  // namespace neurostrike
