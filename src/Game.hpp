#pragma once

#include "Board.hpp"
#include "BoardRenderer.hpp"
#include "UCIEngine.hpp"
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

class Game {
public:
    Game();

    bool init();
    void run();

private:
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

    // Game state
    Board board_;
    Color playerSide_ = Color::White;   // Human plays white
    Color currentSide_ = Color::White;
    GameState state_ = GameState::Playing;

    // Interaction
    Square selectedSquare_{-1, -1};
    Square hoverSquare_{-1, -1};
    std::vector<Move> legalMoves_;
    bool engineThinking_ = false;

    // Rendering
    BoardRenderer renderer_;

    // AI
    std::unique_ptr<UCIEngine> engine_;
    int engineDepth_ = 8;   // Stockfish search depth

    // UI overlay
    sf::Font font_;
    sf::Text statusText_;
    bool showStatus_ = false;
    float statusTimer_ = 0.f;
};

} // namespace Chess
