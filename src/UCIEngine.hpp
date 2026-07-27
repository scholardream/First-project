#pragma once

#include "Board.hpp"
#include <string>

namespace Chess {

class UCIEngine {
public:
    explicit UCIEngine(const std::string& enginePath = "stockfish");

    // Ask the engine for the best move from the current position.
    // Returns true if a move was found, false otherwise (engine missing, error, etc.)
    bool findBestMove(const Board& board, int depth, Move& outMove);

    // Fallback: pick a random legal move (used when engine is unavailable)
    static Move randomLegalMove(const Board& board, Color side);

    bool isAvailable() const { return available_; }

private:
    std::string enginePath_;
    bool available_ = false;

    bool executeEngine(const std::string& commands, std::string& output);
};

} // namespace Chess
