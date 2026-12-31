#pragma once

#include <SDL.h>
#include <SDL_mixer.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace neurostrike {

struct SdlTextureDeleter {
    void operator()(SDL_Texture* tex) const noexcept {
        if (tex != nullptr) SDL_DestroyTexture(tex);
    }
};

struct MixChunkDeleter {
    void operator()(Mix_Chunk* chunk) const noexcept {
        if (chunk != nullptr) Mix_FreeChunk(chunk);
    }
};

struct MixMusicDeleter {
    void operator()(Mix_Music* music) const noexcept {
        if (music != nullptr) Mix_FreeMusic(music);
    }
};

using TexturePtr = std::unique_ptr<SDL_Texture, SdlTextureDeleter>;
using ChunkPtr = std::unique_ptr<Mix_Chunk, MixChunkDeleter>;
using MusicPtr = std::unique_ptr<Mix_Music, MixMusicDeleter>;

/**
 * RAII manager for SDL_image textures and SDL_mixer sound effects and music.
 */
class AssetManager {
public:
    void init(SDL_Renderer* renderer);
    void shutdown();

    SDL_Texture* texture(const std::string& name) const;
    void playSfx(const std::string& name) const;
    void playPositionalSfx(const std::string& name, float dx, float dy, float maxDist = 750.0f) const;
    bool playVoice(const std::string& character, const std::string& event, int index);
    void setSfxVolume(int percent);
    void setMusicVolume(int percent);

private:
    void loadTexture(SDL_Renderer* renderer, const std::string& name, const std::string& relPath);
    void loadSfx(const std::string& name, const std::string& relPath);

    bool imgInitialized_ = false;
    bool audioReady_ = false;
    int sfxVolume_ = 80;
    int musicVolume_ = 50;

    std::unordered_map<std::string, TexturePtr> textures_;
    TexturePtr missingTex_;
    mutable std::unordered_set<std::string> warnedMissing_;
    std::unordered_map<std::string, ChunkPtr> sfx_;
    MusicPtr music_;
};

}  // namespace neurostrike
