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

// Crazyhouse pocket planes (pieces in hand): Pawn..Queen x 2 colors.
constexpr int POCKET_PLANES = 10;
constexpr int CRAZYHOUSE_PLANES = PLANES + POCKET_PLANES;  // 28

// Crazyhouse policy: normal moves keep 0..4095 (from*64+to); drops occupy
// 4096..4415 as 4096 + pieceIdx*64 + targetSquare, pieceIdx Pawn(0)..Queen(4).
constexpr int DROP_POLICY_SIZE = 5 * BOARD_SQUARES;                     // 320
constexpr int CRAZYHOUSE_POLICY_SIZE = POLICY_SIZE + DROP_POLICY_SIZE;  // 4416

// Encode a position as PLANES * BOARD_SQUARES float32 values (plane-major).
std::vector<float> encodeBoard(const Board& board);

// Encode a crazyhouse position: the standard 18 planes plus 10 "pieces in
// hand" pocket planes (channels 18..27), each filled with count / 8.0f.
std::vector<float> encodeCrazyhouseBoard(const Board& board);

// Policy index for a move: from * 64 + to (promotion folds into queen).
int moveToIndex(const Move& move);

// Inverse mapping: policy index -> (from, to) squares.
std::pair<Square, Square> indexToMove(int index);

// Crazyhouse policy index: normal moves map like moveToIndex; drops map to
// POLICY_SIZE + pieceIdx*64 + target. pieceIdx = Pawn(0)..Queen(4).
int moveToCrazyhouseIndex(const Move& move);

// Inverse of moveToCrazyhouseIndex (drops come back with from == {-1,-1}).
Move crazyhouseIndexToMove(int index);

} // namespace NeuralNet

} // namespace Chess
