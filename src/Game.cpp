#include "Game.hpp"
#include <iostream>

namespace Chess {

namespace {

void centerText(sf::Text& text, float x, float y) {
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    text.setPosition(x, y);
}

} // namespace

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

    windowWidth_ = renderer_.boardSize() + 2 * renderer_.margin();
    windowHeight_ = renderer_.windowHeight();
    window_.create(sf::VideoMode(static_cast<unsigned>(windowWidth_),
                                 static_cast<unsigned>(windowHeight_)),
                   "Crazyhouse", sf::Style::Close);
    window_.setFramerateLimit(60);

    // Only engine available for crazyhouse is the random-legal-move engine
    // (no crazyhouse neural net or Stockfish yet).
    randomEngine_ = std::make_unique<RandomEngine>();

    return true;
}

void Game::run() {
    while (window_.isOpen()) {
        if (appState_ == AppState::Menu) {
            processMenuEvents();
            renderMenu();
        } else {
            processEvents();
            update();
            render();
        }
    }
}

void Game::processMenuEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
            return;
        }

        if (event.type == sf::Event::KeyPressed) {
            switch (event.key.code) {
                case sf::Keyboard::Up:
                case sf::Keyboard::W:
                    menuSelection_ = 1 - menuSelection_;
                    break;
                case sf::Keyboard::Down:
                case sf::Keyboard::S:
                    menuSelection_ = 1 - menuSelection_;
                    break;
                case sf::Keyboard::Num1:
                    menuSelection_ = 0;
                    break;
                case sf::Keyboard::Num2:
                    menuSelection_ = 1;
                    break;
                case sf::Keyboard::Enter:
                case sf::Keyboard::Space:
                    startGame(menuSelection_ == 0 ? GameMode::HumanVsRandom : GameMode::HumanVsHuman);
                    return;
                default:
                    break;
            }
        }

        if (event.type == sf::Event::MouseMoved) {
            float y = event.mouseMove.y;
            if (y >= 292.f && y < 348.f) menuSelection_ = 0;
            else if (y >= 362.f && y < 418.f) menuSelection_ = 1;
        }

        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            float y = event.mouseButton.y;
            if (y >= 292.f && y < 348.f) {
                startGame(GameMode::HumanVsRandom);
                return;
            }
            if (y >= 362.f && y < 418.f) {
                startGame(GameMode::HumanVsHuman);
                return;
            }
        }
    }
}

void Game::renderMenu() {
    window_.clear(renderer_.bgColor());

    sf::Text title("Crazyhouse", font_, 54);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color::White);
    centerText(title, windowWidth_ / 2.f, 170.f);
    window_.draw(title);

    sf::Text subtitle("Choose a mode", font_, 22);
    subtitle.setFillColor(sf::Color(0xAA, 0xAA, 0xAA));
    centerText(subtitle, windowWidth_ / 2.f, 235.f);
    window_.draw(subtitle);

    const char* labels[] = { "vs Random Engine", "hot-seat (human vs human)" };
    for (int i = 0; i < 2; ++i) {
        bool selected = (i == menuSelection_);
        sf::Text item(labels[i], font_, 30);
        item.setFillColor(selected ? sf::Color(0xFF, 0xD7, 0x00) : sf::Color(0xC8, 0xC8, 0xC8));
        if (selected) item.setStyle(sf::Text::Bold);
        centerText(item, windowWidth_ / 2.f, 320.f + i * 70.f);

        if (selected) {
            sf::FloatRect b = item.getGlobalBounds();
            sf::RectangleShape box(sf::Vector2f(b.width + 40.f, b.height + 20.f));
            box.setFillColor(sf::Color(0xFF, 0xD7, 0x00, 0x18));
            box.setOutlineColor(sf::Color(0xFF, 0xD7, 0x00, 0x80));
            box.setOutlineThickness(1.f);
            box.setPosition(b.left - 20.f, b.top - 10.f);
            window_.draw(box);
        }
        window_.draw(item);
    }

    sf::Text hint("1 / 2  or  Up / Down  to select    Enter  to start", font_, 16);
    hint.setFillColor(sf::Color(0x80, 0x80, 0x80));
    centerText(hint, windowWidth_ / 2.f, 590.f);
    window_.draw(hint);

    window_.display();
}

void Game::startGame(GameMode mode) {
    mode_ = mode;
    board_.resetToStartingPosition();
    board_.setCrazyhouse(true);
    currentSide_ = Color::White;
    playerSide_ = Color::White;
    state_ = GameState::Playing;
    selectedSquare_ = Square{-1, -1};
    hoverSquare_ = Square{-1, -1};
    selectedDrop_ = PieceType::None;
    engineThinking_ = false;
    engine_ = (mode_ == GameMode::HumanVsRandom) ? randomEngine_.get() : nullptr;
    legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);
    appState_ = AppState::Playing;
}

void Game::processEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
            return;
        }

        if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::Escape) {
                appState_ = AppState::Menu;
                return;
            }
            if (event.key.code == sf::Keyboard::R) {
                startGame(mode_);
                return;
            }
        }

        if (state_ != GameState::Playing) continue;
        bool humanTurn = (mode_ == GameMode::HumanVsHuman) || (currentSide_ == playerSide_);
        if (!humanTurn) continue;

        if (event.type == sf::Event::MouseMoved) {
            hoverSquare_ = renderer_.pixelToSquare(event.mouseMove.x, event.mouseMove.y);
        }

        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            int x = event.mouseButton.x;
            int y = event.mouseButton.y;

            // Pocket click: select a piece to drop.
            Color pocketColor = Color::White;
            PieceType pt = renderer_.pixelToPocketPiece(x, y, pocketColor);
            if (pt != PieceType::None) {
                if (pocketColor == currentSide_ && board_.piecesInHand(pocketColor, pt) > 0) {
                    selectedDrop_ = (selectedDrop_ == pt) ? PieceType::None : pt;
                    selectedSquare_ = Square{-1, -1};
                }
                continue;
            }

            Square sq = renderer_.pixelToSquare(x, y);
            if (selectedDrop_ != PieceType::None) {
                tryDrop(sq);
            } else {
                trySelectSquare(sq);
            }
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
        if (!p.isEmpty() && p.color == currentSide_) {
            selectedSquare_ = sq;
        } else {
            selectedSquare_ = Square{-1, -1};
        }
        selectedDrop_ = PieceType::None;
        return;
    }

    if (!p.isEmpty() && p.color == currentSide_) {
        selectedSquare_ = sq;
        selectedDrop_ = PieceType::None;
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

    applyMove(board_, chosen, currentSide_);

    currentSide_ = (currentSide_ == Color::White) ? Color::Black : Color::White;
    selectedSquare_ = Square{-1, -1};
    selectedDrop_ = PieceType::None;

    checkGameEnd();
    if (state_ == GameState::Playing) {
        legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);
    }
}

void Game::tryDrop(Square to) {
    if (selectedDrop_ == PieceType::None || !to.valid()) return;

    for (const auto& mv : legalMoves_) {
        if (mv.isDrop() && mv.dropped == selectedDrop_ && mv.to == to) {
            applyMove(board_, mv, currentSide_);

            currentSide_ = (currentSide_ == Color::White) ? Color::Black : Color::White;
            selectedDrop_ = PieceType::None;
            selectedSquare_ = Square{-1, -1};

            checkGameEnd();
            if (state_ == GameState::Playing) {
                legalMoves_ = MoveValidator::generateLegalMoves(board_, currentSide_);
            }
            return;
        }
    }
    // Not a legal drop; deselect.
    selectedDrop_ = PieceType::None;
}

void Game::makeEngineMove() {
    Move bestMove;
    bool ok = engine_->findBestMove(board_, 0, bestMove);
    if (!ok) {
        bestMove = randomLegalMove(board_, currentSide_);
    }

    if (bestMove.to.valid() && (bestMove.isDrop() || bestMove.from.valid())) {
        applyMove(board_, bestMove, currentSide_);
    }

    currentSide_ = (currentSide_ == Color::White) ? Color::Black : Color::White;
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

    bool humanTurn = (mode_ == GameMode::HumanVsHuman) || (currentSide_ == playerSide_);
    if (!humanTurn && !engineThinking_ && engine_) {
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
    renderer_.render(window_, board_, legalMoves_, selectedSquare_, hoverSquare_, selectedDrop_);

    if (state_ != GameState::Playing || showStatus_) {
        std::string msg;
        switch (state_) {
            case GameState::Checkmate:
                msg = (currentSide_ == Color::White)
                          ? "Checkmate! Black wins.\nR: restart   Esc: menu"
                          : "Checkmate! White wins.\nR: restart   Esc: menu";
                break;
            case GameState::Stalemate:
                msg = "Stalemate!\nR: restart   Esc: menu";
                break;
            case GameState::Draw:
                msg = "Draw!\nR: restart   Esc: menu";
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
            centerText(text, static_cast<float>(windowWidth_) / 2.f, static_cast<float>(windowHeight_) / 2.f);
            window_.draw(text);
        }
    }

    window_.display();
}

} // namespace Chess
