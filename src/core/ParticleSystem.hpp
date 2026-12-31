#pragma once

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace neurostrike {

struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 0.0f;
    float maxLife = 0.3f;
    int size = 4;
    SDL_Color color{255, 255, 255, 255};
};

/**
 * Lightweight pooled particle system for hit sparks, muzzle bursts, and decoy rings.
 */
class ParticleSystem {
public:
    void clear() { particles_.clear(); }

    void spawnBurst(float x, float y, int count, float speed, float life, int size, SDL_Color color) {
        constexpr float kTwoPi = 6.28318530718f;
        for (int i = 0; i < count; ++i) {
            const float angle = (static_cast<float>(i) / static_cast<float>(std::max(1, count))) * kTwoPi +
                                static_cast<float>((i * 37) % 10) * 0.05f;
            const float spd = speed * (0.55f + static_cast<float>((i * 19) % 10) * 0.06f);
            Particle p;
            p.x = x;
            p.y = y;
            p.vx = std::cos(angle) * spd;
            p.vy = std::sin(angle) * spd;
            p.life = life;
            p.maxLife = life;
            p.size = size;
            p.color = color;
            particles_.push_back(p);
        }
    }

    void update(float dt) {
        for (auto& p : particles_) {
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vx *= std::max(0.0f, 1.0f - 5.0f * dt);
            p.vy *= std::max(0.0f, 1.0f - 5.0f * dt);
            p.life -= dt;
        }
        particles_.erase(
            std::remove_if(particles_.begin(), particles_.end(),
                           [](const Particle& p) { return p.life <= 0.0f; }),
            particles_.end());
    }

    void render(SDL_Renderer* renderer, float camX, float camY, float zoom = 1.0f, SDL_Texture* softTex = nullptr) const {
        for (const auto& p : particles_) {
            const float alphaRatio = std::clamp(p.life / std::max(0.001f, p.maxLife), 0.0f, 1.0f);
            const Uint8 a = static_cast<Uint8>(static_cast<float>(p.color.a) * alphaRatio);
            const int sz = std::max(2, static_cast<int>(std::lround(static_cast<float>(p.size) * zoom * 1.6f)));
            SDL_Rect r{
                static_cast<int>(std::lround((p.x - camX) * zoom)) - sz / 2,
                static_cast<int>(std::lround((p.y - camY) * zoom)) - sz / 2,
                sz,
                sz
            };
            if (softTex != nullptr) {
                SDL_SetTextureColorMod(softTex, p.color.r, p.color.g, p.color.b);
                SDL_SetTextureAlphaMod(softTex, a);
                SDL_RenderCopy(renderer, softTex, nullptr, &r);
            } else {
                SDL_SetRenderDrawColor(renderer, p.color.r, p.color.g, p.color.b, a);
                SDL_RenderFillRect(renderer, &r);
            }
        }
    }

private:
    std::vector<Particle> particles_;
};

}  // namespace neurostrike
