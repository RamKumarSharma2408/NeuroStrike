#include "core/Game.hpp"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::string screenshotDir;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--screenshots") {
            screenshotDir = argv[i + 1];
            break;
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

    game.run();
    return 0;
}
