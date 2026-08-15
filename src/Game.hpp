#pragma once

#include "Board.hpp"
#include "BoardRenderer.hpp"
#include "Engine.hpp"
#include "MoveValidator.hpp"
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

namespace Chess {

enum class GameState {
    Playing,
    Checkmate,
    Stalemate,
    Draw
};

enum class GameMode {
    HumanVsEngine,   // human plays White, engine plays Black
    SelfPlay         // engine plays both sides (watch mode)
};

enum class AppState {
    Menu,
    Playing
};

class Game {
public:
    Game();

    bool init();
    void run();

private:
    void processMenuEvents();
    void renderMenu();
    void startGame(GameMode mode);

    void processEvents();
    void update();
    void render();

    void trySelectSquare(Square sq);
    void tryMove(Square to);
    void makeEngineMove();
    void checkGameEnd();

    // Window
    sf::RenderWindow window_;
    int windowWidth_ = 720;
    int windowHeight_ = 720;

    // App / game state
    AppState appState_ = AppState::Menu;
    GameMode mode_ = GameMode::HumanVsEngine;
    Board board_;
    Color playerSide_ = Color::White;   // Human plays White (mode 1 only)
    Color currentSide_ = Color::White;
    GameState state_ = GameState::Playing;

    // Interaction
    Square selectedSquare_{-1, -1};
    Square hoverSquare_{-1, -1};
    std::vector<Move> legalMoves_;
    bool engineThinking_ = false;

    // Menu
    int menuSelection_ = 0;

    // Rendering
    BoardRenderer renderer_;

    // AI
    std::unique_ptr<Engine> humanModeEngine_;  // Stockfish (or random fallback)
    std::unique_ptr<Engine> selfPlayEngine_;   // MCTS (neural net or heuristic)
    Engine* engine_ = nullptr;                 // active engine for the current game
    int engineDepth_ = 8;        // search depth for the UCI engine
    int mctsIterations_ = 200;   // MCTS iterations per move in self-play
    float selfPlayDelay_ = 0.6f; // pause between engine moves in self-play
    float selfPlayTimer_ = 0.f;

    // UI overlay
    sf::Font font_;
    sf::Text statusText_;
    bool showStatus_ = false;
    float statusTimer_ = 0.f;
};

} // namespace Chess
