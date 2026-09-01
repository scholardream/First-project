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
    HumanVsRandom,   // human plays White, random engine plays Black (crazyhouse)
    HumanVsHuman     // hot-seat: human plays both sides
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
    void tryDrop(Square to);
    void makeEngineMove();
    void checkGameEnd();

    // Window
    sf::RenderWindow window_;
    int windowWidth_ = 720;
    int windowHeight_ = 720;

    // App / game state
    AppState appState_ = AppState::Menu;
    GameMode mode_ = GameMode::HumanVsHuman;
    Board board_;
    Color playerSide_ = Color::White;   // human side in HumanVsRandom
    Color currentSide_ = Color::White;
    GameState state_ = GameState::Playing;

    // Interaction
    Square selectedSquare_{-1, -1};
    Square hoverSquare_{-1, -1};
    PieceType selectedDrop_ = PieceType::None;  // pocket piece selected for a drop
    std::vector<Move> legalMoves_;
    bool engineThinking_ = false;

    // Menu
    int menuSelection_ = 0;

    // Rendering
    BoardRenderer renderer_;

    // AI
    std::unique_ptr<Engine> randomEngine_;  // random legal-move engine (crazyhouse)
    Engine* engine_ = nullptr;              // active engine for the current game
    float selfPlayDelay_ = 0.6f;
    float selfPlayTimer_ = 0.f;

    // UI overlay
    sf::Font font_;
    sf::Text statusText_;
    bool showStatus_ = false;
    float statusTimer_ = 0.f;
};

} // namespace Chess
