#include "Game.hpp"
#include "MCTSEngine.hpp"
#include "TorchEvaluator.hpp"
#include "UCIEngine.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace Chess {

namespace {

void centerText(sf::Text& text, float x, float y) {
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    text.setPosition(x, y);
}

// Locate the Stockfish executable. Tries, in order:
//   1. any stockfish*.exe next to the game or in a ./stockfish/ subfolder
//   2. "stockfish" on PATH
std::string findStockfishPath() {
    namespace fs = std::filesystem;

    auto isStockfishExe = [](const fs::path& p) {
        std::string name = p.filename().string();
        std::string lower = name;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return ext == ".exe" && lower.rfind("stockfish", 0) == 0;
    };

    std::vector<fs::path> dirs{fs::current_path(), fs::current_path() / "stockfish"};
    for (const auto& dir : dirs) {
        std::error_code ec;
        if (!fs::is_directory(dir, ec)) continue;
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (ec) break;
            if (entry.is_regular_file(ec) && isStockfishExe(entry.path())) {
                return entry.path().string();
            }
        }
    }
    return "stockfish";  // fall back to PATH lookup
}

std::shared_ptr<Evaluator> createEvaluator() {
#ifdef CHESS_WITH_LIBTORCH
    const char* modelPath = "chessnet_scripted.pt";
    std::ifstream f(modelPath);
    if (f.good()) {
        try {
            return std::make_shared<TorchEvaluator>(modelPath, true);
        } catch (const std::exception& e) {
            std::cerr << "Failed to load " << modelPath << ": " << e.what() << "\n";
            std::cerr << "Falling back to heuristic evaluator.\n";
        }
    }
#endif
    return std::make_shared<HeuristicEvaluator>();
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

    int w = renderer_.boardSize() + 2 * renderer_.margin();
    int h = renderer_.boardSize() + 2 * renderer_.margin();
    window_.create(sf::VideoMode(static_cast<unsigned>(w), static_cast<unsigned>(h)),
                   "Just a Chess Game",
                   sf::Style::Close);
    window_.setFramerateLimit(60);

    std::string stockfishPath = findStockfishPath();
    auto uci = std::make_unique<UCIEngine>(stockfishPath);
    if (uci->isAvailable()) {
        std::cerr << "Stockfish engine ready: " << stockfishPath << "\n";
        humanModeEngine_ = std::move(uci);
    } else {
        std::cerr << "Stockfish not found. AI will use random moves.\n";
        std::cerr << "Drop stockfish.exe into this folder or a 'stockfish' subfolder,\n";
        std::cerr << "or put it on PATH.\n";
        humanModeEngine_ = std::make_unique<RandomEngine>();
    }

    selfPlayEngine_ = std::make_unique<MCTSEngine>(createEvaluator(), mctsIterations_);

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
                    startGame(menuSelection_ == 0 ? GameMode::HumanVsEngine : GameMode::SelfPlay);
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
                startGame(GameMode::HumanVsEngine);
                return;
            }
            if (y >= 362.f && y < 418.f) {
                startGame(GameMode::SelfPlay);
                return;
            }
        }
    }
}

void Game::renderMenu() {
    window_.clear(renderer_.bgColor());

    sf::Text title("Just a Chess Game", font_, 54);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color::White);
    centerText(title, windowWidth_ / 2.f, 170.f);
    window_.draw(title);

    sf::Text subtitle("Choose a mode", font_, 22);
    subtitle.setFillColor(sf::Color(0xAA, 0xAA, 0xAA));
    centerText(subtitle, windowWidth_ / 2.f, 235.f);
    window_.draw(subtitle);

    const char* labels[] = { "Play vs Stockfish", "Watch AI self-play" };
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
    engine_ = (mode_ == GameMode::HumanVsEngine) ? humanModeEngine_.get() : selfPlayEngine_.get();
    board_.resetToStartingPosition();
    currentSide_ = Color::White;
    playerSide_ = Color::White;
    state_ = GameState::Playing;
    selectedSquare_ = Square{-1, -1};
    hoverSquare_ = Square{-1, -1};
    engineThinking_ = false;
    selfPlayTimer_ = selfPlayDelay_;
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

        // Board input below only applies on the human player's turn.
        if (state_ != GameState::Playing) continue;
        if (mode_ != GameMode::HumanVsEngine) continue;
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

    applyMove(board_, chosen, playerSide_);

    currentSide_ = (currentSide_ == Color::White) ? Color::Black : Color::White;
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
        bestMove = randomLegalMove(board_, currentSide_);
    }

    if (bestMove.from.valid() && bestMove.to.valid()) {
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

    bool humanTurn = (mode_ == GameMode::HumanVsEngine) && (currentSide_ == playerSide_);
    if (!humanTurn && !engineThinking_) {
        if (mode_ == GameMode::SelfPlay) {
            selfPlayTimer_ -= 1.f / 60.f;
            if (selfPlayTimer_ <= 0.f) {
                selfPlayTimer_ = selfPlayDelay_;
                engineThinking_ = true;
                makeEngineMove();
            }
        } else {
            engineThinking_ = true;
            makeEngineMove();
        }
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
