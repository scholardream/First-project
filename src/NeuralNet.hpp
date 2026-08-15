#pragma once

#include "Board.hpp"
#include <utility>
#include <vector>

namespace Chess {

// Shared encoding constants. MUST match training/chessnet.py and the spec in
// training/README.md (this is the Python<->C++ contract).
namespace NeuralNet {

constexpr int PLANES = 18;
constexpr int BOARD_SIZE = 8;
constexpr int BOARD_SQUARES = 64;
constexpr int POLICY_SIZE = 4096;  // from * 64 + to

// Encode a position as PLANES * BOARD_SQUARES float32 values (plane-major).
std::vector<float> encodeBoard(const Board& board);

// Policy index for a move: from * 64 + to (promotion folds into queen).
int moveToIndex(const Move& move);

// Inverse mapping: policy index -> (from, to) squares.
std::pair<Square, Square> indexToMove(int index);

} // namespace NeuralNet

} // namespace Chess
