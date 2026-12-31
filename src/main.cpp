#include "core/Game.hpp"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::string screenshotDir;
    bool autoplay = false;
    bool benchmark30 = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "--screenshots" || arg == "--screenshot") && i + 1 < argc) {
            screenshotDir = argv[++i];
        } else if (arg == "--autoplay") {
            autoplay = true;
        } else if (arg == "--benchmark30") {
            benchmark30 = true;
        }
    }

    neurostrike::Game game;
    std::string error;
    if (!game.init("data/levels/level1.json", error)) {
        std::cerr << "Startup error: " << error << '\n';
        return 1;
    }

    if (!screenshotDir.empty()) {
        if (!game.captureScreenshots(screenshotDir, error)) {
            std::cerr << "Screenshot error: " << error << '\n';
            return 1;
        }
        return 0;
    }
    if (autoplay || benchmark30) {
        if (!game.runAutoplay(benchmark30, error)) {
            std::cerr << "Autoplay error: " << error << '\n';
            return 1;
        }
        return 0;
    }

    game.run();
    return 0;
}
