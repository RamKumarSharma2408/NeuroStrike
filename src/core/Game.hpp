#pragma once

#include "ai/Guard.hpp"
#include "core/Camera.hpp"
#include "core/SdlDeleters.hpp"
#include "world/TileMap.hpp"

#include <string>
#include <vector>

namespace neurostrike {

/**
 * Owns the SDL window, renderer, camera, 60 FPS game loop, and Milestone 2 stealth AI.
 */
class Game {
public:
    bool init(const std::string& levelPath, std::string& outError);
    void run();

private:
    void handleEvents();
    void update(float dt);
    void render();
    void renderVisionCone(const Guard& guard);
    void renderAlertMeter();
    void renderDebugOverlay();

    bool running_ = false;
    bool sdlInitialized_ = false;
    bool debugOverlay_ = false;

    WindowPtr window_;
    RendererPtr renderer_;
    Camera camera_{1280, 720};
    TileMap tileMap_;

    NS_RectF playerRect_{0.0f, 0.0f, 28.0f, 28.0f};
    float playerSpeed_ = 220.0f;
    float playerSoundRadius_ = 0.0f;

    std::vector<Guard> guards_;
};

}  // namespace neurostrike
