#pragma once

#include "Board.hpp"
#include <SFML/Graphics.hpp>
#include <vector>

namespace Chess {

class BoardRenderer {
public:
    BoardRenderer();

    bool loadResources();

    void render(sf::RenderTarget& target, const Board& board,
                const std::vector<Move>& legalMoves = {},
                Square selected = Square{-1, -1},
                Square hover = Square{-1, -1},
                PieceType selectedDrop = PieceType::None);

    Square pixelToSquare(int x, int y) const;
    sf::FloatRect squareToRect(Square sq) const;

    // If (x, y) is inside a pocket piece slot, set outColor to the pocket owner
    // and return the piece type; otherwise return PieceType::None.
    PieceType pixelToPocketPiece(int x, int y, Color& outColor) const;

    int boardSize() const { return boardSize_; }
    int squareSize() const { return squareSize_; }
    int margin() const { return margin_; }
    int pocketHeight() const { return pocketHeight_; }
    int windowHeight() const { return boardSize_ + 2 * margin_ + pocketHeight_; }
    sf::Color bgColor() const { return bgColor_; }

private:
    int boardSize_ = 640;
    int margin_ = 40;
    int squareSize_ = 80;
    int pocketHeight_ = 64;

    sf::Font font_;
    bool fontLoaded_ = false;

    sf::Color lightSquare_ = sf::Color(0xF0, 0xD9, 0xB5);
    sf::Color darkSquare_  = sf::Color(0xB5, 0x88, 0x63);
    sf::Color bgColor_     = sf::Color(0x31, 0x2E, 0x2B);
    sf::Color moveHint_    = sf::Color(0x00, 0xFF, 0x00, 0x40);

    void drawSquare(sf::RenderTarget& target, Square sq, sf::Color color);
    void drawPiece(sf::RenderTarget& target, Piece piece, Square sq);
    void drawPieceGlyph(sf::RenderTarget& target, PieceType type, Color color,
                        float cx, float cy, float size);
    void drawPocket(sf::RenderTarget& target, const Board& board, Color side,
                    PieceType selectedDrop);
    void drawLabels(sf::RenderTarget& target);

    float pocketBarY() const { return static_cast<float>(boardSize_ + 2 * margin_); }
    float pocketSlotX(Color side, int slot) const;
};

} // namespace Chess
