#pragma once

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace neurostrike {

struct Footprint {
    float x = 0.0f;
    float y = 0.0f;
    float life = 3.5f;
};

struct ShellCasing {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 8.0f;
};

struct RainDrop {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 420.0f;
};

struct Critter {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 25.0f;
    float vy = 0.0f;
    float timer = 1.5f;
};

/**
 * Ambient world life: rain/dust, warm flickering lamps, footprints, shell casings, and critters.
 */
class Atmosphere {
public:
    void init(int viewW, int viewH, bool outdoorRain) {
        footprints_.clear();
        casings_.clear();
        rain_.clear();
        critters_.clear();
        outdoorRain_ = outdoorRain;

        for (int i = 0; i < 65; ++i) {
            RainDrop d;
            d.x = static_cast<float>((i * 97) % std::max(1, viewW));
            d.y = static_cast<float>((i * 53) % std::max(1, viewH));
            d.speed = outdoorRain_ ? (380.0f + (i % 5) * 40.0f) : (18.0f + (i % 4) * 6.0f);
            rain_.push_back(d);
        }

        for (int i = 0; i < 4; ++i) {
            Critter c;
            c.x = 180.0f + i * 280.0f;
            c.y = 140.0f + i * 160.0f;
            c.vx = (i % 2 == 0) ? 28.0f : -28.0f;
            critters_.push_back(c);
        }
    }

    void addFootprint(float x, float y) {
        if (footprints_.size() > 140) footprints_.erase(footprints_.begin());
        footprints_.push_back(Footprint{x, y, 3.5f});
    }

    void addShellCasing(float x, float y, float dirX, float dirY) {
        if (casings_.size() > 90) casings_.erase(casings_.begin());
        // Eject perpendicular to aim direction
        ShellCasing s;
        s.x = x;
        s.y = y;
        s.vx = -dirY * 85.0f + dirX * 15.0f;
        s.vy = dirX * 85.0f + dirY * 15.0f;
        s.life = 8.0f;
        casings_.push_back(s);
    }

    void update(float dt, int viewW, int viewH) {
        clock_ += dt;
        for (auto& fp : footprints_) fp.life -= dt;
        footprints_.erase(
            std::remove_if(footprints_.begin(), footprints_.end(), [](const Footprint& f) { return f.life <= 0.0f; }),
            footprints_.end());

        for (auto& c : casings_) {
            c.x += c.vx * dt;
            c.y += c.vy * dt;
            c.vx *= std::max(0.0f, 1.0f - 8.0f * dt);
            c.vy *= std::max(0.0f, 1.0f - 8.0f * dt);
            c.life -= dt;
        }
        casings_.erase(
            std::remove_if(casings_.begin(), casings_.end(), [](const ShellCasing& s) { return s.life <= 0.0f; }),
            casings_.end());

        for (auto& d : rain_) {
            d.y += d.speed * dt;
            d.x += (outdoorRain_ ? -65.0f : 8.0f) * dt;
            if (d.y > viewH) d.y -= static_cast<float>(viewH);
            if (d.x < 0) d.x += static_cast<float>(viewW);
            if (d.x > viewW) d.x -= static_cast<float>(viewW);
        }

        for (auto& cr : critters_) {
            cr.x += cr.vx * dt;
            cr.y += cr.vy * dt;
            cr.timer -= dt;
            if (cr.timer <= 0.0f) {
                cr.timer = 1.6f;
                cr.vx = -cr.vx;
            }
        }
    }

    void renderWorld(SDL_Renderer* renderer, float camX, float camY, float zoom = 1.0f) const {
        for (const auto& fp : footprints_) {
            const Uint8 a = static_cast<Uint8>(std::clamp(fp.life / 3.5f, 0.0f, 1.0f) * 85.0f);
            SDL_SetRenderDrawColor(renderer, 18, 22, 30, a);
            const int sz = std::max(2, static_cast<int>(std::lround(4.0f * zoom)));
            SDL_Rect r{static_cast<int>(std::lround((fp.x - camX) * zoom)) - sz / 2,
                       static_cast<int>(std::lround((fp.y - camY) * zoom)) - sz / 2, sz, sz};
            SDL_RenderFillRect(renderer, &r);
        }

        for (const auto& c : casings_) {
            const Uint8 a = static_cast<Uint8>(std::clamp(c.life / 2.0f, 0.0f, 1.0f) * 220.0f);
            SDL_SetRenderDrawColor(renderer, 225, 190, 75, a);
            const int w = std::max(2, static_cast<int>(std::lround(3.0f * zoom)));
            const int h = std::max(2, static_cast<int>(std::lround(2.0f * zoom)));
            SDL_Rect r{static_cast<int>(std::lround((c.x - camX) * zoom)),
                       static_cast<int>(std::lround((c.y - camY) * zoom)), w, h};
            SDL_RenderFillRect(renderer, &r);
        }

        for (const auto& cr : critters_) {
            SDL_SetRenderDrawColor(renderer, 75, 65, 60, 190);
            const int w = std::max(3, static_cast<int>(std::lround(5.0f * zoom)));
            const int h = std::max(2, static_cast<int>(std::lround(3.0f * zoom)));
            SDL_Rect r{static_cast<int>(std::lround((cr.x - camX) * zoom)),
                       static_cast<int>(std::lround((cr.y - camY) * zoom)), w, h};
            SDL_RenderFillRect(renderer, &r);
        }
    }

    void renderScreenWeather(SDL_Renderer* renderer) const {
        if (outdoorRain_) {
            SDL_SetRenderDrawColor(renderer, 150, 190, 230, 55);
            for (const auto& d : rain_) {
                SDL_RenderDrawLineF(renderer, d.x, d.y, d.x - 3.0f, d.y + 12.0f);
            }
        } else {
            SDL_SetRenderDrawColor(renderer, 195, 210, 230, 35);
            for (const auto& d : rain_) {
                SDL_Rect m{static_cast<int>(d.x), static_cast<int>(d.y), 2, 2};
                SDL_RenderFillRect(renderer, &m);
            }
        }
    }

    float clock() const { return clock_; }

private:
    bool outdoorRain_ = true;
    float clock_ = 0.0f;
    std::vector<Footprint> footprints_;
    std::vector<ShellCasing> casings_;
    std::vector<RainDrop> rain_;
    std::vector<Critter> critters_;
};

}  // namespace neurostrike
