#include "BoardRenderer.hpp"
#include <cmath>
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
                           Square selected, Square hover, PieceType selectedDrop) {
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

    // Crazyhouse pocket bar (black on the left, white on the right).
    if (board.isCrazyhouse()) {
        drawPocket(target, board, Color::Black, selectedDrop);
        drawPocket(target, board, Color::White, selectedDrop);
    }
}

Square BoardRenderer::pixelToSquare(int x, int y) const {
    int col = (x - margin_) / squareSize_;
    int row = (y - margin_) / squareSize_;
    if (col < 0 || col > 7 || row < 0 || row > 7) return Square{-1, -1};
    return Square{row, col};
}

PieceType BoardRenderer::pixelToPocketPiece(int x, int y, Color& outColor) const {
    float py = pocketBarY();
    if (y < py || y > py + pocketHeight_) return PieceType::None;

    const PieceType order[5] = {PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
                                PieceType::Rook, PieceType::Queen};
    for (Color side : {Color::Black, Color::White}) {
        for (int i = 0; i < 5; ++i) {
            float cx = pocketSlotX(side, i);
            if (std::abs(static_cast<float>(x) - cx) <= 22.0f) {
                outColor = side;
                return order[i];
            }
        }
    }
    return PieceType::None;
}

sf::FloatRect BoardRenderer::squareToRect(Square sq) const {
    float x = static_cast<float>(margin_ + sq.col * squareSize_);
    float y = static_cast<float>(margin_ + sq.row * squareSize_);
    return sf::FloatRect(x, y, static_cast<float>(squareSize_), static_cast<float>(squareSize_));
}

float BoardRenderer::pocketSlotX(Color side, int slot) const {
    float base = (side == Color::Black) ? static_cast<float>(margin_)
                                        : (boardSize_ + 2 * margin_) / 2.0f;
    return base + 24.0f + slot * 44.0f;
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
    float cx = static_cast<float>(margin_ + sq.col * squareSize_ + squareSize_ / 2);
    float cy = static_cast<float>(margin_ + sq.row * squareSize_ + squareSize_ / 2);
    drawPieceGlyph(target, piece.type, piece.color, cx, cy, squareSize_ * 0.75f);
}

void BoardRenderer::drawPieceGlyph(sf::RenderTarget& target, PieceType type, Color color,
                                   float cx, float cy, float size) {
    if (!fontLoaded_) {
        // Fallback: colored circle.
        sf::CircleShape circle(size * 0.4f);
        circle.setOrigin(size * 0.4f, size * 0.4f);
        circle.setPosition(cx, cy);
        circle.setFillColor(color == Color::White ? sf::Color::White : sf::Color(0x22, 0x22, 0x22));
        circle.setOutlineColor(sf::Color(0x88, 0x88, 0x88));
        circle.setOutlineThickness(2.f);
        target.draw(circle);
        return;
    }

    // Filled glyphs (solid silhouettes), indexed by PieceType (Pawn=1..King=6).
    static const wchar_t pieceGlyphs[] = {0, L'\x265F', L'\x265E', L'\x265D', L'\x265C', L'\x265B', L'\x265A'};

    int idx = static_cast<int>(type);
    if (idx < 1 || idx > 6) return;
    bool isWhite = (color == Color::White);

    sf::Text text;
    text.setFont(font_);
    text.setString(std::wstring(1, pieceGlyphs[idx]));
    text.setCharacterSize(static_cast<unsigned>(size));
    if (isWhite) {
        text.setFillColor(sf::Color(0xFF, 0xFF, 0xFF));
        text.setOutlineColor(sf::Color(0x40, 0x40, 0x40));
        text.setOutlineThickness(size * 0.035f);
    } else {
        text.setFillColor(sf::Color(0x1A, 0x1A, 0x1A));
        text.setOutlineColor(sf::Color(0x8C, 0x8C, 0x8C));
        text.setOutlineThickness(size * 0.02f);
    }

    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(cx, cy);
    target.draw(text);
}

void BoardRenderer::drawPocket(sf::RenderTarget& target, const Board& board, Color side,
                               PieceType selectedDrop) {
    const PieceType order[5] = {PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
                                PieceType::Rook, PieceType::Queen};
    float cy = pocketBarY() + pocketHeight_ / 2.0f;

    for (int i = 0; i < 5; ++i) {
        int count = board.piecesInHand(side, order[i]);
        if (count <= 0) continue;

        float cx = pocketSlotX(side, i);
        float size = pocketHeight_ * 0.6f;
        drawPieceGlyph(target, order[i], side, cx, cy, size);

        if (count > 1) {
            sf::Text n(std::to_string(count), font_, static_cast<unsigned>(size * 0.35f));
            n.setFillColor(sf::Color::White);
            n.setOutlineColor(sf::Color(0, 0, 0, 180));
            n.setOutlineThickness(1.5f);
            sf::FloatRect b = n.getLocalBounds();
            n.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
            n.setPosition(cx + size * 0.35f, cy - size * 0.35f);
            target.draw(n);
        }

        if (selectedDrop == order[i]) {
            sf::CircleShape ring(size * 0.55f);
            ring.setOrigin(size * 0.55f, size * 0.55f);
            ring.setPosition(cx, cy);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor(sf::Color(0xFF, 0xD7, 0x00));
            ring.setOutlineThickness(2.5f);
            target.draw(ring);
        }
    }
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
