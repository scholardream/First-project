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
                Square selected = Square{-1,-1},
                Square hover = Square{-1,-1});

    Square pixelToSquare(int x, int y) const;
    sf::FloatRect squareToRect(Square sq) const;

    int boardSize() const { return boardSize_; }
    int squareSize() const { return squareSize_; }
    int margin() const { return margin_; }
    sf::Color bgColor() const { return bgColor_; }

private:
    int boardSize_ = 640;
    int margin_ = 40;
    int squareSize_ = 80;

    sf::Font font_;
    bool fontLoaded_ = false;

    sf::Color lightSquare_ = sf::Color(0xF0, 0xD9, 0xB5);
    sf::Color darkSquare_  = sf::Color(0xB5, 0x88, 0x63);
    sf::Color bgColor_     = sf::Color(0x31, 0x2E, 0x2B);
    sf::Color highlight_   = sf::Color(0xFF, 0xFF, 0x00, 0x60);
    sf::Color moveHint_    = sf::Color(0x00, 0xFF, 0x00, 0x40);

    void drawSquare(sf::RenderTarget& target, Square sq, sf::Color color);
    void drawPiece(sf::RenderTarget& target, Piece piece, Square sq);
    void drawLabels(sf::RenderTarget& target);
};

} // namespace Chess
