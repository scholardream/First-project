#include "BoardRenderer.hpp"
#include <iostream>

namespace Chess {

BoardRenderer::BoardRenderer() {
    squareSize_ = boardSize_ / 8;
}

bool BoardRenderer::loadResources() {
    // Try a few common system fonts that support chess unicode symbols
    const char* fontPaths[] = {
        "C:/Windows/Fonts/seguisym.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        nullptr
    };

    for (int i = 0; fontPaths[i]; ++i) {
        if (font_.loadFromFile(fontPaths[i])) {
            fontLoaded_ = true;
            break;
        }
    }

    if (!fontLoaded_) {
        std::cerr << "Warning: Could not load a font with chess symbols. "
                     "Pieces will be shown as letters.\n";
    }
    return true;
}

void BoardRenderer::render(sf::RenderTarget& target, const Board& board,
                           const std::vector<Move>& legalMoves,
                           Square selected, Square hover) {
    // Background
    target.clear(bgColor_);

    // Draw board squares
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Square sq{r, c};
            bool isLight = ((r + c) % 2) == 0;
            sf::Color sqColor = isLight ? lightSquare_ : darkSquare_;

            // Highlight selected square
            if (sq == selected) {
                sqColor = sf::Color(0xFF, 0xE0, 0x00, 0x90);
            }
            // Highlight hover
            else if (sq == hover && hover.valid()) {
                sqColor = sf::Color(0xFF, 0xFF, 0xFF, 0x40);
            }

            drawSquare(target, sq, sqColor);

            // Draw piece
            Piece p = board.pieceAt(sq);
            if (!p.isEmpty()) {
                drawPiece(target, p, sq);
            }
        }
    }

    // Draw legal move hints (dots on target squares)
    for (const auto& mv : legalMoves) {
        if (mv.from == selected) {
            int cx = margin_ + mv.to.col * squareSize_ + squareSize_ / 2;
            int cy = margin_ + mv.to.row * squareSize_ + squareSize_ / 2;
            int radius = squareSize_ / 6;

            sf::CircleShape dot(static_cast<float>(radius));
            dot.setOrigin(static_cast<float>(radius), static_cast<float>(radius));
            dot.setPosition(static_cast<float>(cx), static_cast<float>(cy));

            bool isCapture = !board.pieceAt(mv.to).isEmpty() || mv.to == board.enPassantTarget();
            if (isCapture) {
                dot.setFillColor(sf::Color::Transparent);
                dot.setOutlineColor(moveHint_);
                dot.setOutlineThickness(3.f);
            } else {
                dot.setFillColor(moveHint_);
            }
            target.draw(dot);
        }
    }

    drawLabels(target);
}

Square BoardRenderer::pixelToSquare(int x, int y) const {
    int col = (x - margin_) / squareSize_;
    int row = (y - margin_) / squareSize_;
    if (col < 0 || col > 7 || row < 0 || row > 7) return Square{-1, -1};
    return Square{row, col};
}

sf::FloatRect BoardRenderer::squareToRect(Square sq) const {
    float x = static_cast<float>(margin_ + sq.col * squareSize_);
    float y = static_cast<float>(margin_ + sq.row * squareSize_);
    return sf::FloatRect(x, y, static_cast<float>(squareSize_), static_cast<float>(squareSize_));
}

void BoardRenderer::drawSquare(sf::RenderTarget& target, Square sq, sf::Color color) {
    sf::RectangleShape rect(sf::Vector2f(static_cast<float>(squareSize_), static_cast<float>(squareSize_)));
    rect.setPosition(
        static_cast<float>(margin_ + sq.col * squareSize_),
        static_cast<float>(margin_ + sq.row * squareSize_)
    );
    rect.setFillColor(color);
    target.draw(rect);
}

void BoardRenderer::drawPiece(sf::RenderTarget& target, Piece piece, Square sq) {
    if (!fontLoaded_) {
        // Fallback: draw a colored circle with letter
        float x = static_cast<float>(margin_ + sq.col * squareSize_);
        float y = static_cast<float>(margin_ + sq.row * squareSize_);
        float sz = static_cast<float>(squareSize_);

        sf::CircleShape circle(sz * 0.4f);
        circle.setPosition(x + sz * 0.1f, y + sz * 0.1f);
        circle.setFillColor(piece.color == Color::White ? sf::Color::White : sf::Color(0x22, 0x22, 0x22));
        circle.setOutlineColor(sf::Color(0x88, 0x88, 0x88));
        circle.setOutlineThickness(2.f);
        target.draw(circle);
        return;
    }

    // Unicode chess symbols, indexed by PieceType (Pawn=1 .. King=6).
    // We always draw the FILLED ("black") glyphs so every piece renders as a
    // solid silhouette; white vs black is conveyed purely by fill + outline.
    // Order: Pawn, Knight, Bishop, Rook, Queen, King.
    static const wchar_t pieceGlyphs[] = {0, L'\x265F', L'\x265E', L'\x265D', L'\x265C', L'\x265B', L'\x265A'};

    int idx = static_cast<int>(piece.type);
    if (idx < 1 || idx > 6) return;

    wchar_t ch = pieceGlyphs[idx];
    bool isWhite = (piece.color == Color::White);

    sf::Text text;
    text.setFont(font_);
    text.setString(std::wstring(1, ch));
    text.setCharacterSize(static_cast<unsigned>(squareSize_ * 0.75f));
    if (isWhite) {
        // White pieces: white fill with a dark outline so they read clearly on light squares.
        text.setFillColor(sf::Color(0xFF, 0xFF, 0xFF));
        text.setOutlineColor(sf::Color(0x40, 0x40, 0x40));
        text.setOutlineThickness(squareSize_ * 0.035f);
    } else {
        // Black pieces: near-black fill with a subtle light outline for contrast on dark squares.
        text.setFillColor(sf::Color(0x1A, 0x1A, 0x1A));
        text.setOutlineColor(sf::Color(0x8C, 0x8C, 0x8C));
        text.setOutlineThickness(squareSize_ * 0.02f);
    }

    // Center the text in the square
    sf::FloatRect bounds = text.getLocalBounds();
    float x = static_cast<float>(margin_ + sq.col * squareSize_ + squareSize_ / 2);
    float y = static_cast<float>(margin_ + sq.row * squareSize_ + squareSize_ / 2);
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(x, y);

    target.draw(text);
}

void BoardRenderer::drawLabels(sf::RenderTarget& target) {
    if (!fontLoaded_) return;

    sf::Text text;
    text.setFont(font_);
    text.setCharacterSize(static_cast<unsigned>(margin_ * 0.4f));
    text.setFillColor(sf::Color(0xAA, 0xAA, 0xAA));

    // Files (a-h) at bottom
    for (int c = 0; c < 8; ++c) {
        char file = static_cast<char>('a' + c);
        text.setString(std::string(1, file));
        sf::FloatRect b = text.getLocalBounds();
        float x = static_cast<float>(margin_ + c * squareSize_ + squareSize_ / 2);
        float y = static_cast<float>(margin_ + boardSize_ + 4);
        text.setOrigin(b.left + b.width / 2.f, 0);
        text.setPosition(x, y);
        target.draw(text);
    }

    // Ranks (1-8) at left
    for (int r = 0; r < 8; ++r) {
        char rank = static_cast<char>('8' - r);
        text.setString(std::string(1, rank));
        sf::FloatRect b = text.getLocalBounds();
        float x = static_cast<float>(margin_ - 8);
        float y = static_cast<float>(margin_ + r * squareSize_ + squareSize_ / 2);
        text.setOrigin(b.left + b.width, b.top + b.height / 2.f);
        text.setPosition(x, y);
        target.draw(text);
    }
}

} // namespace Chess
