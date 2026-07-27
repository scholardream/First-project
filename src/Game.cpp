#include "Game.hpp"
#include <iostream>

namespace Chess {

Game::Game() = default;

bool Game::init() {
    renderer_.loadResources();

    const char* uiFonts[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        nullptr
    };
    for (int i = 0; uiFonts[i]; ++i) {
        if (font_.loadFromFile(uiFonts[i])) break;
    }
    statusText_.setFont(font_);
    statusText_.setCharacterSize(24);
    statusText_.setFillColor(sf::Color::White);

    int w = renderer_.boardSize() + 2 * renderer_.margin();
    int h = renderer_.boardSize() + 2 * renderer_.margin();
    window_.create(sf::VideoMode(static_cast<unsigned>(w), static_cast<unsigned>(h)),
                   "Just a Chess Game",
                   sf::Style::Close);
    window_.setFramerateLimit(60);

    engine_ = std::make_unique<UCIEngine>("stockfish");
    if (!engine_->isAvailable()) {
        std::cerr << "Stockfish not found. AI will use random moves.\n";
        std::cerr << "Install Stockfish and ensure 'stockfish' is in PATH.\n";
    }

    board_.resetToStartingPosition();
    legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);

    return true;
}

void Game::run() {
    while (window_.isOpen()) {
        processEvents();
        update();
        render();
    }
}

void Game::processEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
        }

        if (state_ != GameState::Playing) continue;
        if (currentSide_ != playerSide_) continue;

        if (event.type == sf::Event::MouseButtonPressed) {
            if (event.mouseButton.button == sf::Mouse::Left) {
                Square sq = renderer_.pixelToSquare(event.mouseButton.x, event.mouseButton.y);
                trySelectSquare(sq);
            }
        }

        if (event.type == sf::Event::MouseMoved) {
            hoverSquare_ = renderer_.pixelToSquare(event.mouseMove.x, event.mouseMove.y);
        }

        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::R) {
            board_.resetToStartingPosition();
            currentSide_ = Color::White;
            state_ = GameState::Playing;
            selectedSquare_ = Square{-1, -1};
            legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);
        }
    }
}

void Game::trySelectSquare(Square sq) {
    if (!sq.valid()) {
        selectedSquare_ = Square{-1, -1};
        return;
    }

    Piece p = board_.pieceAt(sq);

    if (selectedSquare_.valid()) {
        for (const auto& mv : legalMoves_) {
            if (mv.from == selectedSquare_ && mv.to == sq) {
                tryMove(sq);
                return;
            }
        }
        if (!p.isEmpty() && p.color == playerSide_) {
            selectedSquare_ = sq;
        } else {
            selectedSquare_ = Square{-1, -1};
        }
        return;
    }

    if (!p.isEmpty() && p.color == playerSide_) {
        selectedSquare_ = sq;
    }
}

void Game::tryMove(Square to) {
    Move chosen{selectedSquare_, to};
    bool found = false;
    for (const auto& mv : legalMoves_) {
        if (mv.from == selectedSquare_ && mv.to == to) {
            chosen = mv;
            found = true;
            break;
        }
    }
    if (!found) return;

    Piece movingPiece = board_.pieceAt(chosen.from);
    board_.makeMove(chosen);

    if (chosen.promotion != PieceType::None) {
        board_.setPiece(to, Piece{chosen.promotion, playerSide_});
    }

    if (movingPiece.type == PieceType::Pawn && to == board_.enPassantTarget()) {
        int epRow = (playerSide_ == Color::White) ? to.row + 1 : to.row - 1;
        board_.setPiece(Square{epRow, to.col}, Piece{});
    }

    if (movingPiece.type == PieceType::King) {
        int row = (playerSide_ == Color::White) ? 7 : 0;
        if (chosen.from.row == row && chosen.from.col == 4) {
            if (chosen.to.col == 6) {
                board_.makeMove(Move{Square{row, 7}, Square{row, 5}});
            } else if (chosen.to.col == 2) {
                board_.makeMove(Move{Square{row, 0}, Square{row, 3}});
            }
        }
        board_.revokeCastlingRights(playerSide_);
    }

    if (movingPiece.type == PieceType::Pawn && std::abs(chosen.to.row - chosen.from.row) == 2) {
        int epRow = (chosen.from.row + chosen.to.row) / 2;
        board_.setEnPassantTarget(Square{epRow, chosen.from.col});
    } else {
        board_.setEnPassantTarget(Square{-1, -1});
    }

    currentSide_ = (currentSide_ == Color::White) ? Color::Black : Color::White;
    board_.flipSide();
    selectedSquare_ = Square{-1, -1};

    checkGameEnd();
    if (state_ == GameState::Playing) {
        legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);
    }
}

void Game::makeEngineMove() {
    Move bestMove;
    bool ok = engine_->findBestMove(board_, engineDepth_, bestMove);
    if (!ok) {
        bestMove = UCIEngine::randomLegalMove(board_, currentSide_);
    }

    if (bestMove.from.valid() && bestMove.to.valid()) {
        Piece movingPiece = board_.pieceAt(bestMove.from);
        board_.makeMove(bestMove);
        if (bestMove.promotion != PieceType::None) {
            board_.setPiece(bestMove.to, Piece{bestMove.promotion, currentSide_});
        }

        if (movingPiece.type == PieceType::Pawn && bestMove.to == board_.enPassantTarget()) {
            int epRow = (currentSide_ == Color::White) ? bestMove.to.row + 1 : bestMove.to.row - 1;
            board_.setPiece(Square{epRow, bestMove.to.col}, Piece{});
        }

        if (movingPiece.type == PieceType::King) {
            int row = (currentSide_ == Color::White) ? 7 : 0;
            if (bestMove.from.row == row && bestMove.from.col == 4) {
                if (bestMove.to.col == 6) {
                    board_.makeMove(Move{Square{row, 7}, Square{row, 5}});
                } else if (bestMove.to.col == 2) {
                    board_.makeMove(Move{Square{row, 0}, Square{row, 3}});
                }
            }
            board_.revokeCastlingRights(currentSide_);
        }

        if (movingPiece.type == PieceType::Pawn && std::abs(bestMove.to.row - bestMove.from.row) == 2) {
            int epRow = (bestMove.from.row + bestMove.to.row) / 2;
            board_.setEnPassantTarget(Square{epRow, bestMove.from.col});
        } else {
            board_.setEnPassantTarget(Square{-1, -1});
        }
    }

    currentSide_ = (currentSide_ == Color::White) ? Color::Black : Color::White;
    board_.flipSide();
    engineThinking_ = false;

    checkGameEnd();
    if (state_ == GameState::Playing) {
        legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);
    }
}

void Game::checkGameEnd() {
    auto moves = MoveValidator::generateLegalMoves(board_, currentSide_);
    if (moves.empty()) {
        if (board_.isInCheck(currentSide_)) {
            state_ = GameState::Checkmate;
        } else {
            state_ = GameState::Stalemate;
        }
    }
}

void Game::update() {
    if (state_ != GameState::Playing) return;

    if (currentSide_ != playerSide_ && !engineThinking_) {
        engineThinking_ = true;
        makeEngineMove();
    }

    if (showStatus_) {
        statusTimer_ -= 1.f / 60.f;
        if (statusTimer_ <= 0.f) showStatus_ = false;
    }
}

void Game::render() {
    window_.clear(renderer_.bgColor());
    renderer_.render(window_, board_, legalMoves_, selectedSquare_, hoverSquare_);

    if (state_ != GameState::Playing || showStatus_) {
        std::string msg;
        switch (state_) {
            case GameState::Checkmate:
                msg = (currentSide_ == Color::White) ? "Checkmate! Black wins.\nPress R to restart" : "Checkmate! White wins.\nPress R to restart";
                break;
            case GameState::Stalemate:
                msg = "Stalemate!\nPress R to restart";
                break;
            case GameState::Draw:
                msg = "Draw!\nPress R to restart";
                break;
            default:
                msg = statusText_.getString();
                break;
        }

        if (!msg.empty()) {
            sf::RectangleShape overlay(sf::Vector2f(static_cast<float>(windowWidth_), static_cast<float>(windowHeight_)));
            overlay.setFillColor(sf::Color(0, 0, 0, 180));
            window_.draw(overlay);

            sf::Text text;
            text.setFont(font_);
            text.setString(msg);
            text.setCharacterSize(32);
            text.setFillColor(sf::Color::White);
            text.setStyle(sf::Text::Bold);

            sf::FloatRect b = text.getLocalBounds();
            text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
            text.setPosition(static_cast<float>(windowWidth_) / 2.f, static_cast<float>(windowHeight_) / 2.f);
            window_.draw(text);
        }
    }

    window_.display();
}

} // namespace Chess
