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
        const float effW = static_cast<float>(viewW_) / zoom_;
        const float effH = static_cast<float>(viewH_) / zoom_;
        const float maxCamX = std::max(0.0f, static_cast<float>(worldW) - effW);
        const float maxCamY = std::max(0.0f, static_cast<float>(worldH) - effH);

        x_ = std::clamp(targetX - effW * 0.5f, 0.0f, maxCamX);
        y_ = std::clamp(targetY - effH * 0.5f, 0.0f, maxCamY);
    }

    void followSmooth(float targetX, float targetY, int worldW, int worldH, float dt, float stiffness = 10.0f) {
        followSmoothLookAhead(targetX, targetY, 0.0f, 0.0f, worldW, worldH, dt, stiffness);
    }

    void followSmoothLookAhead(float targetX,
                               float targetY,
                               float lookOffsetX,
                               float lookOffsetY,
                               int worldW,
                               int worldH,
                               float dt,
                               float stiffness = 10.0f) {
        const float effW = static_cast<float>(viewW_) / zoom_;
        const float effH = static_cast<float>(viewH_) / zoom_;
        const float maxCamX = std::max(0.0f, static_cast<float>(worldW) - effW);
        const float maxCamY = std::max(0.0f, static_cast<float>(worldH) - effH);
        const float desiredX = std::clamp(targetX + lookOffsetX - effW * 0.5f, 0.0f, maxCamX);
        const float desiredY = std::clamp(targetY + lookOffsetY - effH * 0.5f, 0.0f, maxCamY);

        const float alpha = 1.0f - std::exp(-stiffness * std::max(0.0f, dt));
        x_ += (desiredX - x_) * alpha;
        y_ += (desiredY - y_) * alpha;
    }

    void setZoom(float zoom) { zoom_ = std::clamp(zoom, 0.5f, 2.5f); }
    float zoom() const { return zoom_; }

    float x() const { return x_; }
    float y() const { return y_; }
    int viewWidth() const { return viewW_; }
    int viewHeight() const { return viewH_; }

private:
    float x_ = 0.0f;
    float y_ = 0.0f;
    float zoom_ = 1.25f;
    int viewW_ = 1280;
    int viewH_ = 720;
};

}  // namespace neurostrike
