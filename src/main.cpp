#include "Game.hpp"
#include <iostream>

int main() {
    try {
        Chess::Game game;
        if (!game.init()) {
            std::cerr << "Failed to initialize game.\n";
            return 1;
        }
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
