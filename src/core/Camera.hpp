#pragma once

#include <algorithm>

namespace neurostrike {

/**
 * 2D viewport camera that follows a world-space target and clamps to map bounds.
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
