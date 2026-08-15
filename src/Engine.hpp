#pragma once

#include "Board.hpp"
#include "MoveValidator.hpp"
#include <cstddef>
#include <ctime>
#include <random>

namespace Chess {

// A chess engine backend. The game only ever asks "what move do you play for
// this position?"; concrete backends can be Stockfish over UCI, a self-play
// neural net with MCTS (LCZero-style), or a random fallback.
class Engine {
public:
    virtual ~Engine() = default;

    virtual bool isAvailable() const { return false; }

    // Ask for a move. Returns false if no move could be produced.
    virtual bool findBestMove(const Board& board, int depth, Move& outMove) = 0;
};

// Pick a uniformly random legal move for `side`.
inline Move randomLegalMove(const Board& board, Color side) {
    auto moves = MoveValidator::generateLegalMoves(board, side);
    if (moves.empty()) return Move{};
    static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
    std::uniform_int_distribution<size_t> dist(0, moves.size() - 1);
    return moves[dist(rng)];
}

// Fallback backend that returns a uniformly random legal move.
class RandomEngine : public Engine {
public:
    bool isAvailable() const override { return true; }

    bool findBestMove(const Board& board, int /*depth*/, Move& outMove) override {
        outMove = randomLegalMove(board, board.sideToMove());
        return outMove.from.valid() && outMove.to.valid();
    }
};

} // namespace Chess
