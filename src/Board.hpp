#pragma once

#include <array>
#include <string>
#include <vector>

namespace Chess {

enum class PieceType : uint8_t {
    None = 0,
    Pawn, Knight, Bishop, Rook, Queen, King
};

enum class Color : uint8_t {
    White, Black
};

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::White;

    bool isEmpty() const { return type == PieceType::None; }
    char toChar() const;          // 'P' 'n' etc.
    static Piece fromChar(char c);
};

struct Square {
    int row = -1;   // 0..7, 0 = rank 8
    int col = -1;   // 0..7, 0 = file a
    bool valid() const { return row >= 0 && row < 8 && col >= 0 && col < 8; }
    bool operator==(const Square& o) const { return row == o.row && col == o.col; }
    std::string toNotation() const;   // e.g. "e2"
    static Square fromNotation(const std::string& s);
};

struct Move {
    Square from;
    Square to;
    PieceType promotion = PieceType::None;  // for pawn promotion
    PieceType dropped = PieceType::None;    // crazyhouse: piece dropped from pocket
    bool isDrop() const { return dropped != PieceType::None; }
    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && promotion == o.promotion && dropped == o.dropped;
    }
};

class Board {
public:
    Board();

    // Setup
    void resetToStartingPosition();
    bool loadFromFEN(const std::string& fen);
    std::string toFEN() const;

    // Queries
    Piece pieceAt(Square sq) const;
    Piece pieceAt(int row, int col) const;
    void setPiece(Square sq, Piece p);
    void setPiece(int row, int col, Piece p);

    // Mutations
    bool makeMove(const Move& move);   // simple move, no validation
    void undoMove(const Move& move, Piece captured);

    // State
    Color sideToMove() const { return sideToMove_; }
    void flipSide() { sideToMove_ = (sideToMove_ == Color::White) ? Color::Black : Color::White; }

    Square kingSquare(Color c) const;
    bool isSquareAttacked(Square sq, Color by) const;
    bool isInCheck(Color c) const;

    // Castling rights
    bool canCastleKingside(Color c) const;
    bool canCastleQueenside(Color c) const;
    void revokeCastlingRights(Color c);
    void revokeKingside(Color c);
    void revokeQueenside(Color c);

    // En passant target
    Square enPassantTarget() const { return epTarget_; }
    void setEnPassantTarget(Square sq) { epTarget_ = sq; }

    // Halfmove clock (for 50-move rule)
    int halfmoveClock() const { return halfmoveClock_; }
    void setHalfmoveClock(int n) { halfmoveClock_ = n; }

    // Crazyhouse pocket (pieces in hand, available to drop). Indexed by
    // (color == White ? 0 : 5) + (type - 1) for Pawn(0)..Queen(4); kings are
    // never held in hand. Standard chess keeps all pockets at 0.
    bool isCrazyhouse() const { return crazyhouse_; }
    void setCrazyhouse(bool v) { crazyhouse_ = v; }
    int piecesInHand(Color c, PieceType t) const;
    void setPiecesInHand(Color c, PieceType t, int count);
    void addToHand(Color c, PieceType t);
    void removeFromHand(Color c, PieceType t);

private:
    std::array<std::array<Piece, 8>, 8> squares_;
    Color sideToMove_ = Color::White;
    Square epTarget_{-1, -1};
    bool whiteKingside_ = true;
    bool whiteQueenside_ = true;
    bool blackKingside_ = true;
    bool blackQueenside_ = true;
    int halfmoveClock_ = 0;
    int fullmoveNumber_ = 1;
    bool crazyhouse_ = false;
    std::array<int, 10> pockets_{};
};

// Apply a fully-legal move with all side effects: castling rook move, en
// passant capture, promotion, castling-rights updates and en passant target,
// then flip the side to move. `side` must equal board.sideToMove().
void applyMove(Board& board, const Move& move, Color side);

} // namespace Chess
