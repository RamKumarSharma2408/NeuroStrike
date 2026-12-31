#pragma once

#include <algorithm>
#include <cmath>

namespace neurostrike {

/**
 * 2D viewport camera that follows a world-space target with optional smooth damping
 * and clamps to map bounds.
 */
class Camera {
public:
    Camera(int viewW, int viewH) : viewW_(viewW), viewH_(viewH) {}

    void follow(float targetX, float targetY, int worldW, int worldH) {
        const float maxCamX = static_cast<float>(std::max(0, worldW - viewW_));
        const float maxCamY = static_cast<float>(std::max(0, worldH - viewH_));

        x_ = std::clamp(targetX - static_cast<float>(viewW_) * 0.5f, 0.0f, maxCamX);
        y_ = std::clamp(targetY - static_cast<float>(viewH_) * 0.5f, 0.0f, maxCamY);
    }

    void followSmooth(float targetX, float targetY, int worldW, int worldH, float dt, float stiffness = 10.0f) {
        const float maxCamX = static_cast<float>(std::max(0, worldW - viewW_));
        const float maxCamY = static_cast<float>(std::max(0, worldH - viewH_));
        const float desiredX = std::clamp(targetX - static_cast<float>(viewW_) * 0.5f, 0.0f, maxCamX);
        const float desiredY = std::clamp(targetY - static_cast<float>(viewH_) * 0.5f, 0.0f, maxCamY);

        const float alpha = 1.0f - std::exp(-stiffness * std::max(0.0f, dt));
        x_ += (desiredX - x_) * alpha;
        y_ += (desiredY - y_) * alpha;
    }

    float x() const { return x_; }
    float y() const { return y_; }
    int viewWidth() const { return viewW_; }
    int viewHeight() const { return viewH_; }

private:
    float x_ = 0.0f;
    float y_ = 0.0f;
    int viewW_ = 1280;
    int viewH_ = 720;
};

}  // namespace neurostrike
