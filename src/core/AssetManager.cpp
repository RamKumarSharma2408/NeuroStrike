#include "core/AssetManager.hpp"

#include <SDL_image.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>

namespace neurostrike {

namespace {

std::string resolveAssetPath(const std::string& relPath) {
    const std::string local = "assets/" + relPath;
    if (std::filesystem::exists(local)) {
        return local;
    }
#ifdef NEUROSTRIKE_SOURCE_ASSETS_DIR
    const std::filesystem::path fallback = std::filesystem::path(NEUROSTRIKE_SOURCE_ASSETS_DIR) / relPath;
    if (std::filesystem::exists(fallback)) {
        return fallback.string();
    }
#endif
    return local;
}

}  // namespace

void AssetManager::init(SDL_Renderer* renderer) {
    if (renderer != nullptr) {
        SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, 16, 16, 32, SDL_PIXELFORMAT_RGBA32);
        if (surf != nullptr) {
            SDL_FillRect(surf, nullptr, SDL_MapRGBA(surf->format, 255, 0, 255, 255));
            missingTex_.reset(SDL_CreateTextureFromSurface(renderer, surf));
            SDL_FreeSurface(surf);
        }

        // Procedural soft radial drop-shadow texture (64x64)
        SDL_Surface* shadowSurf = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_RGBA32);
        if (shadowSurf != nullptr) {
            auto* px = static_cast<Uint32*>(shadowSurf->pixels);
            for (int y = 0; y < 64; ++y) {
                for (int x = 0; x < 64; ++x) {
                    const float dx = (static_cast<float>(x) - 31.5f) / 31.5f;
                    const float dy = (static_cast<float>(y) - 31.5f) / 31.5f;
                    const float d = std::sqrt(dx * dx + dy * dy);
                    const float a = std::max(0.0f, 1.0f - d);
                    const Uint8 alpha = static_cast<Uint8>(std::clamp(a * a * 165.0f, 0.0f, 255.0f));
                    px[y * 64 + x] = SDL_MapRGBA(shadowSurf->format, 0, 0, 0, alpha);
                }
            }
            TexturePtr tex(SDL_CreateTextureFromSurface(renderer, shadowSurf));
            if (tex) {
                SDL_SetTextureBlendMode(tex.get(), SDL_BLENDMODE_BLEND);
                textures_["soft_shadow"] = std::move(tex);
            }
            SDL_FreeSurface(shadowSurf);
        }

        // Procedural soft radial light texture (128x128) for additive lightmap
        SDL_Surface* lightSurf = SDL_CreateRGBSurfaceWithFormat(0, 128, 128, 32, SDL_PIXELFORMAT_RGBA32);
        if (lightSurf != nullptr) {
            auto* px = static_cast<Uint32*>(lightSurf->pixels);
            for (int y = 0; y < 128; ++y) {
                for (int x = 0; x < 128; ++x) {
                    const float dx = (static_cast<float>(x) - 63.5f) / 63.5f;
                    const float dy = (static_cast<float>(y) - 63.5f) / 63.5f;
                    const float d = std::sqrt(dx * dx + dy * dy);
                    const float falloff = std::max(0.0f, 1.0f - d);
                    const Uint8 intensity = static_cast<Uint8>(std::clamp(falloff * falloff * 255.0f, 0.0f, 255.0f));
                    px[y * 128 + x] = SDL_MapRGBA(lightSurf->format, intensity, intensity, intensity, 255);
                }
            }
            TexturePtr tex(SDL_CreateTextureFromSurface(renderer, lightSurf));
            if (tex) {
                SDL_SetTextureBlendMode(tex.get(), SDL_BLENDMODE_ADD);
                textures_["soft_light"] = std::move(tex);
            }
            SDL_FreeSurface(lightSurf);
        }
    }

    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != 0) {
        imgInitialized_ = true;
        // Kenney top-down character poses (Gate 0 & Gate 3)
        loadTexture(renderer, "hitman_silencer", "topdown/Hitman 1/hitman1_silencer.png");
        loadTexture(renderer, "hitman_gun", "topdown/Hitman 1/hitman1_gun.png");
        loadTexture(renderer, "hitman_machine", "topdown/Hitman 1/hitman1_machine.png");
        loadTexture(renderer, "hitman_reload", "topdown/Hitman 1/hitman1_reload.png");
        loadTexture(renderer, "hitman_hold", "topdown/Hitman 1/hitman1_hold.png");
        loadTexture(renderer, "hitman_stand", "topdown/Hitman 1/hitman1_stand.png");

        loadTexture(renderer, "soldier_gun", "topdown/Soldier 1/soldier1_gun.png");
        loadTexture(renderer, "soldier_machine", "topdown/Soldier 1/soldier1_machine.png");
        loadTexture(renderer, "soldier_hold", "topdown/Soldier 1/soldier1_hold.png");
        loadTexture(renderer, "soldier_reload", "topdown/Soldier 1/soldier1_reload.png");
        loadTexture(renderer, "soldier_stand", "topdown/Soldier 1/soldier1_stand.png");

        loadTexture(renderer, "robot_gun", "topdown/Robot 1/robot1_gun.png");
        loadTexture(renderer, "manblue_gun", "topdown/Man Blue/manBlue_gun.png");
        loadTexture(renderer, "survivor_gun", "topdown/Survivor 1/survivor1_gun.png");

        loadTexture(renderer, "player", "topdown/Hitman 1/hitman1_silencer.png");
        loadTexture(renderer, "guard", "topdown/Soldier 1/soldier1_gun.png");

        // Kenney top-down tiles
        const char* tileIds[] = {
            "01", "02", "03", "04", "05", "06", "07", "08",
            "09", "10", "11", "12", "13", "14", "15", "16",
            "19", "20", "42", "43", "44", "45", "46", "47",
            "129", "130", "133", "156", "157",
            "183", "235", "237", "238", "239", "268", "295", "320", "350",
            "500", "520"
        };
        for (const char* id : tileIds) {
            const std::string key = std::string("tile_") + id;
            loadTexture(renderer, key, "topdown/Tiles/" + key + ".png");
        }

        // Kenney smoke pack
        loadTexture(renderer, "smoke_puff", "smokeparticleassets/PNG/Black smoke/blackSmoke00.png");

        // Legacy/prop sprites
        loadTexture(renderer, "floor", "topdown/Tiles/tile_07.png");
        loadTexture(renderer, "wall", "sprites/wall.png");
        loadTexture(renderer, "door_locked", "sprites/door_locked.png");
        loadTexture(renderer, "terminal", "sprites/terminal.png");
        loadTexture(renderer, "alarm", "sprites/alarm.png");
        loadTexture(renderer, "upgrade", "sprites/upgrade.png");
        loadTexture(renderer, "pickup_hp", "sprites/pickup_hp.png");
        loadTexture(renderer, "pickup_ammo", "sprites/pickup_ammo.png");
        loadTexture(renderer, "extraction", "sprites/extraction.png");
        loadTexture(renderer, "crate", "topdown/Tiles/tile_129.png");
        loadTexture(renderer, "barrel", "sprites/barrel.png");
        loadTexture(renderer, "barrel_explosive", "sprites/barrel_explosive.png");
        loadTexture(renderer, "desk", "sprites/desk.png");
        loadTexture(renderer, "bed", "sprites/bed.png");
        loadTexture(renderer, "vehicle", "sprites/vehicle.png");
        loadTexture(renderer, "glass", "sprites/glass.png");
        loadTexture(renderer, "lamp", "sprites/lamp.png");
        loadTexture(renderer, "portrait_cipher", "sprites/portrait_cipher.png");
        loadTexture(renderer, "portrait_vex", "sprites/portrait_vex.png");
        loadTexture(renderer, "portrait_guard", "sprites/portrait_guard.png");
        loadTexture(renderer, "portrait_kaelen", "sprites/portrait_kaelen.png");
    } else {
        std::cerr << "ERROR: IMG_Init failed (" << IMG_GetError() << ").\n";
    }

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0 &&
        Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) == 0) {
        audioReady_ = true;
        loadSfx("shoot", "audio/shoot.wav");
        loadSfx("hit", "audio/hit.wav");
        loadSfx("pickup", "audio/pickup.wav");
        loadSfx("alarm", "audio/alarm.wav");
        loadSfx("puzzle_win", "audio/puzzle_win.wav");
        loadSfx("puzzle_lose", "audio/puzzle_lose.wav");
        loadSfx("explosion", "audio/explosion.wav");
        loadSfx("glass", "audio/glass.wav");
        loadSfx("radio_blip", "audio/radio_blip.wav");
        loadSfx("footstep_grass", "kenney_impactsounds/Audio/footstep_grass_000.ogg");
        loadSfx("footstep_stone", "kenney_impactsounds/Audio/footstep_concrete_000.ogg");
        loadSfx("footstep_wood", "kenney_impactsounds/Audio/footstep_carpet_000.ogg");
        loadSfx("impact_heavy", "kenney_impactsounds/Audio/impactPlate_heavy_000.ogg");
        loadSfx("impact_soft", "kenney_impactsounds/Audio/impactSoft_medium_000.ogg");
        loadSfx("ui_click", "kenney_interfacesounds/Audio/click_001.ogg");
        loadSfx("ui_confirm", "kenney_interfacesounds/Audio/confirmation_001.ogg");
        loadSfx("ui_error", "kenney_interfacesounds/Audio/error_001.ogg");

        const std::string musicPath = resolveAssetPath("audio/music_stealth.wav");
        music_.reset(Mix_LoadMUS(musicPath.c_str()));
        if (music_) {
            Mix_PlayMusic(music_.get(), -1);
        }
        setSfxVolume(sfxVolume_);
        setMusicVolume(musicVolume_);
    } else {
        std::cerr << "Warning: Audio init skipped (" << Mix_GetError() << ").\n";
    }
}

void AssetManager::shutdown() {
    textures_.clear();
    missingTex_.reset();
    warnedMissing_.clear();
    sfx_.clear();
    music_.reset();
    if (audioReady_) {
        Mix_HaltMusic();
        Mix_CloseAudio();
        audioReady_ = false;
    }
    if (imgInitialized_) {
        IMG_Quit();
        imgInitialized_ = false;
    }
}

void AssetManager::loadTexture(SDL_Renderer* renderer, const std::string& name, const std::string& relPath) {
    if (renderer == nullptr) return;
    const std::string path = resolveAssetPath(relPath);
    if (!std::filesystem::exists(path)) {
        std::cerr << "ERROR: Missing asset file for '" << name << "': " << path << "\n";
        return;
    }
    TexturePtr tex(IMG_LoadTexture(renderer, path.c_str()));
    if (tex) {
        textures_[name] = std::move(tex);
    } else {
        std::cerr << "ERROR: Failed to load texture '" << name << "' from " << path
                  << " (" << IMG_GetError() << ")\n";
    }
}

void AssetManager::loadSfx(const std::string& name, const std::string& relPath) {
    const std::string path = resolveAssetPath(relPath);
    ChunkPtr chunk(Mix_LoadWAV(path.c_str()));
    if (chunk) {
        sfx_[name] = std::move(chunk);
    } else {
        std::cerr << "ERROR: Failed to load SFX '" << name << "' from " << path
                  << " (" << Mix_GetError() << ")\n";
    }
}

SDL_Texture* AssetManager::texture(const std::string& name) const {
    const auto it = textures_.find(name);
    if (it != textures_.end()) {
        return it->second.get();
    }
    if (warnedMissing_.insert(name).second) {
        std::cerr << "ERROR: Missing texture lookup '" << name << "' - returning magenta fallback.\n";
    }
    return missingTex_.get();
}

void AssetManager::playSfx(const std::string& name) const {
    if (!audioReady_ || sfxVolume_ <= 0) return;
    const auto it = sfx_.find(name);
    if (it != sfx_.end() && it->second) {
        const int ch = Mix_PlayChannel(-1, it->second.get(), 0);
        if (ch >= 0) Mix_SetPosition(ch, 0, 0);
    }
}

void AssetManager::playPositionalSfx(const std::string& name, float dx, float dy, float maxDist) const {
    if (!audioReady_ || sfxVolume_ <= 0) return;
    const auto it = sfx_.find(name);
    if (it == sfx_.end() || !it->second) return;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist > maxDist) return;
    const int ch = Mix_PlayChannel(-1, it->second.get(), 0);
    if (ch >= 0) {
        const float deg = std::atan2(dx, -dy) * (180.0f / 3.14159265f);
        Sint16 angle = static_cast<Sint16>(std::lround(deg));
        if (angle < 0) angle += 360;
        const Uint8 atten = static_cast<Uint8>(std::clamp((dist / maxDist) * 230.0f, 0.0f, 255.0f));
        Mix_SetPosition(ch, angle, atten);
    }
}

bool AssetManager::playVoice(const std::string& character, const std::string& event, int index) {
    if (!audioReady_ || sfxVolume_ <= 0) return false;
    const std::string key = "voice:" + character + ":" + event + "_" + std::to_string(index);
    auto it = sfx_.find(key);
    if (it == sfx_.end()) {
        const std::string rel = "voice/" + character + "/" + event + "_" + std::to_string(index) + ".ogg";
        std::string full = resolveAssetPath(rel);
        if (!std::filesystem::exists(full)) {
            const int clipIdx = ((std::max(1, index) - 1) % 10) + 1;
            const std::string folder = (character == "vex") ? "Female" : "Male";
            full = resolveAssetPath("kenney_voiceoverpack/" + folder + "/" + std::to_string(clipIdx) + ".ogg");
            if (!std::filesystem::exists(full)) {
                return false;
            }
        }
        ChunkPtr chunk(Mix_LoadWAV(full.c_str()));
        if (!chunk) {
            return false;
        }
        it = sfx_.emplace(key, std::move(chunk)).first;
    }
    if (it->second) {
        const int ch = Mix_PlayChannel(-1, it->second.get(), 0);
        if (ch >= 0) Mix_SetPosition(ch, 0, 0);
        return true;
    }
    return false;
}

void AssetManager::setSfxVolume(int percent) {
    sfxVolume_ = std::clamp(percent, 0, 100);
    if (!audioReady_) return;
    const int vol = (sfxVolume_ * MIX_MAX_VOLUME) / 100;
    Mix_Volume(-1, vol);
}

void AssetManager::setMusicVolume(int percent) {
    musicVolume_ = std::clamp(percent, 0, 100);
    if (!audioReady_) return;
    const int vol = (musicVolume_ * MIX_MAX_VOLUME) / 100;
    Mix_VolumeMusic(vol);
}

}  // namespace neurostrike
