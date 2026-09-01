#pragma once

#include "Board.hpp"
#include <vector>

namespace Chess {

class MoveValidator {
public:
    // Returns all pseudo-legal moves (does not check if king is left in check)
    static std::vector<Move> generatePseudoLegalMoves(const Board& board, Color side);

    // Returns all strictly legal moves (filters out moves that leave king in check)
    static std::vector<Move> generateLegalMoves(const Board& board, Color side);

    // Check if a specific move is legal
    static bool isLegalMove(const Board& board, const Move& move, Color side);

private:
    static void addPawnMoves(std::vector<Move>& moves, const Board& board, Square from, Color side);
    static void addKnightMoves(std::vector<Move>& moves, const Board& board, Square from);
    static void addBishopMoves(std::vector<Move>& moves, const Board& board, Square from);
    static void addRookMoves(std::vector<Move>& moves, const Board& board, Square from);
    static void addQueenMoves(std::vector<Move>& moves, const Board& board, Square from);
    static void addKingMoves(std::vector<Move>& moves, const Board& board, Square from);
    static void addCastlingMoves(std::vector<Move>& moves, const Board& board, Square from, Color side);
    static void addDropMoves(std::vector<Move>& moves, const Board& board, Color side);
};

} // namespace Chess
