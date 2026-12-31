#pragma once

#include "core/AssetManager.hpp"

#include <SDL.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace neurostrike {

/**
 * Loads subtitled dialogue lines from JSON, prevents back-to-back repeats,
 * plays matching voice OGG clips if present, and renders a portrait + typed subtitle box.
 */
class DialogueManager {
public:
    bool loadLines(const std::string& path, std::string& outError);
    void trigger(const std::string& character, const std::string& event, AssetManager& assets);
    void showCustom(const std::string& character, const std::string& text, float duration = 4.2f);
    void update(float dt);
    void render(SDL_Renderer* renderer, int viewW, int viewH, const AssetManager& assets) const;
    void clear();

    bool isActive() const { return activeTimer_ > 0.0f; }
    size_t totalLineCount() const;

private:
    // lines_[character][event] = list of lines
    std::unordered_map<std::string, std::unordered_map<std::string, std::vector<std::string>>> lines_;
    std::unordered_map<std::string, int> lastIndex_;

    std::string activeCharacter_;
    std::string activeText_;
    float visibleChars_ = 0.0f;
    float activeTimer_ = 0.0f;
    unsigned int rngState_ = 1337u;
};

}  // namespace neurostrike
