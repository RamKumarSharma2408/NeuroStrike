#include "core/AssetManager.hpp"

#include <SDL_image.h>
#include <algorithm>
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
    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != 0) {
        imgInitialized_ = true;
        loadTexture(renderer, "floor", "sprites/floor.png");
        loadTexture(renderer, "wall", "sprites/wall.png");
        loadTexture(renderer, "player", "sprites/player.png");
        loadTexture(renderer, "guard", "sprites/guard.png");
        loadTexture(renderer, "door_locked", "sprites/door_locked.png");
        loadTexture(renderer, "terminal", "sprites/terminal.png");
        loadTexture(renderer, "alarm", "sprites/alarm.png");
        loadTexture(renderer, "upgrade", "sprites/upgrade.png");
        loadTexture(renderer, "pickup_hp", "sprites/pickup_hp.png");
        loadTexture(renderer, "pickup_ammo", "sprites/pickup_ammo.png");
        loadTexture(renderer, "extraction", "sprites/extraction.png");
        loadTexture(renderer, "crate", "sprites/crate.png");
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
        std::cerr << "Warning: IMG_Init failed (" << IMG_GetError() << "), using fallback shapes.\n";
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
    TexturePtr tex(IMG_LoadTexture(renderer, path.c_str()));
    if (tex) {
        textures_[name] = std::move(tex);
    }
}

void AssetManager::loadSfx(const std::string& name, const std::string& relPath) {
    const std::string path = resolveAssetPath(relPath);
    ChunkPtr chunk(Mix_LoadWAV(path.c_str()));
    if (chunk) {
        sfx_[name] = std::move(chunk);
    }
}

SDL_Texture* AssetManager::texture(const std::string& name) const {
    const auto it = textures_.find(name);
    return (it != textures_.end()) ? it->second.get() : nullptr;
}

void AssetManager::playSfx(const std::string& name) const {
    if (!audioReady_ || sfxVolume_ <= 0) return;
    const auto it = sfx_.find(name);
    if (it != sfx_.end() && it->second) {
        Mix_PlayChannel(-1, it->second.get(), 0);
    }
}

bool AssetManager::playVoice(const std::string& character, const std::string& event, int index) {
    if (!audioReady_ || sfxVolume_ <= 0) return false;
    const std::string key = "voice:" + character + ":" + event + "_" + std::to_string(index);
    auto it = sfx_.find(key);
    if (it == sfx_.end()) {
        const std::string rel = "voice/" + character + "/" + event + "_" + std::to_string(index) + ".ogg";
        const std::string full = resolveAssetPath(rel);
        if (!std::filesystem::exists(full)) {
            return false;
        }
        ChunkPtr chunk(Mix_LoadWAV(full.c_str()));
        if (!chunk) {
            return false;
        }
        it = sfx_.emplace(key, std::move(chunk)).first;
    }
    if (it->second) {
        Mix_PlayChannel(-1, it->second.get(), 0);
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
