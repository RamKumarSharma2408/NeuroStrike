#include "ui/DialogueManager.hpp"
#include "ui/BitmapFont.hpp"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

namespace neurostrike {

bool DialogueManager::loadLines(const std::string& path, std::string& outError) {
    std::ifstream file(path);
    if (!file.is_open()) {
        outError = "Could not open dialogue file: " + path;
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const nlohmann::json::parse_error& err) {
        outError = std::string("JSON parse error: ") + err.what();
        return false;
    }

    lines_.clear();
    for (auto it = root.begin(); it != root.end(); ++it) {
        if (!it.value().is_object()) continue;
        for (auto ev = it.value().begin(); ev != it.value().end(); ++ev) {
            if (!ev.value().is_array()) continue;
            std::vector<std::string> vec;
            for (const auto& line : ev.value()) {
                if (line.is_string()) vec.push_back(line.get<std::string>());
            }
            if (!vec.empty()) {
                lines_[it.key()][ev.key()] = std::move(vec);
            }
        }
    }
    return !lines_.empty();
}

size_t DialogueManager::totalLineCount() const {
    size_t count = 0;
    for (const auto& ch : lines_) {
        for (const auto& ev : ch.second) {
            count += ev.second.size();
        }
    }
    return count;
}

void DialogueManager::trigger(const std::string& character, const std::string& event, AssetManager& assets) {
    const auto cIt = lines_.find(character);
    if (cIt == lines_.end()) return;
    const auto eIt = cIt->second.find(event);
    if (eIt == cIt->second.end() || eIt->second.empty()) return;

    const auto& pool = eIt->second;
    const std::string key = character + ":" + event;
    int idx = 0;
    if (pool.size() > 1) {
        rngState_ = rngState_ * 1664525u + 1013904223u;
        idx = static_cast<int>(rngState_ % pool.size());
        const auto lastIt = lastIndex_.find(key);
        if (lastIt != lastIndex_.end() && lastIt->second == idx) {
            idx = (idx + 1) % static_cast<int>(pool.size());
        }
    }
    lastIndex_[key] = idx;

    activeCharacter_ = character;
    activeText_ = pool[static_cast<size_t>(idx)];
    visibleChars_ = 0.0f;
    activeTimer_ = 4.2f;

    if (!assets.playVoice(character, event, idx + 1)) {
        assets.playSfx("radio_blip");
    }
}

void DialogueManager::showCustom(const std::string& character, const std::string& text, float duration) {
    activeCharacter_ = character;
    activeText_ = text;
    visibleChars_ = 0.0f;
    activeTimer_ = duration;
}

void DialogueManager::update(float dt) {
    if (activeTimer_ <= 0.0f || dt <= 0.0f) return;
    visibleChars_ = std::min(static_cast<float>(activeText_.size()), visibleChars_ + 60.0f * dt);
    activeTimer_ = std::max(0.0f, activeTimer_ - dt);
}

void DialogueManager::clear() {
    activeTimer_ = 0.0f;
    activeText_.clear();
}

void DialogueManager::render(SDL_Renderer* renderer, int viewW, int viewH, const AssetManager& assets) const {
    if (activeTimer_ <= 0.0f || activeText_.empty()) return;

    constexpr int kBoxW = 640;
    constexpr int kBoxH = 72;
    const int bx = 18;
    const int by = viewH - kBoxH - 42;

    SDL_Rect bg{bx, by, std::min(kBoxW, viewW - 36), kBoxH};
    SDL_SetRenderDrawColor(renderer, 12, 16, 24, 225);
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, 85, 195, 230, 220);
    SDL_RenderDrawRect(renderer, &bg);

    SDL_Rect portRect{bx + 12, by + 12, 48, 48};
    const std::string portKey = "portrait_" + activeCharacter_;
    if (SDL_Texture* portTex = assets.texture(portKey)) {
        SDL_RenderCopy(renderer, portTex, nullptr, &portRect);
    } else {
        SDL_SetRenderDrawColor(renderer, 55, 85, 110, 255);
        SDL_RenderFillRect(renderer, &portRect);
    }

    const size_t shown = std::min(activeText_.size(), static_cast<size_t>(visibleChars_));
    const std::string sub = activeText_.substr(0, shown);

    // Word-wrap into 2 lines at ~64 chars
    const int textX = bx + 72;
    if (sub.size() <= 64) {
        BitmapFont::drawText(renderer, sub, textX, by + 26, 1, SDL_Color{225, 238, 248, 255});
    } else {
        size_t split = sub.rfind(' ', 64);
        if (split == std::string::npos) split = 64;
        BitmapFont::drawText(renderer, sub.substr(0, split), textX, by + 18, 1, SDL_Color{225, 238, 248, 255});
        BitmapFont::drawText(renderer, sub.substr(split + 1), textX, by + 34, 1, SDL_Color{225, 238, 248, 255});
    }
}

}  // namespace neurostrike
