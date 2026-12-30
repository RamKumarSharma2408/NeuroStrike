#include "core/Game.hpp"

#include <iostream>
#include <string>

int main(int /*argc*/, char* /*argv*/[]) {
    neurostrike::Game game;
    std::string error;
    if (!game.init("data/levels/level1.json", error)) {
        std::cerr << "Startup error: " << error << '\n';
        return 1;
    }

    game.run();
    return 0;
}
