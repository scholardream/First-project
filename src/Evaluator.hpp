#pragma once

#include "Board.hpp"
#include <cmath>
#include <vector>

namespace Chess {

// A position evaluator for MCTS. Produces a policy (raw logits over the 4096
// move space) and a value in [-1, 1] from the side-to-move's perspective.
class Evaluator {
public:
    virtual ~Evaluator() = default;

    virtual void evaluate(const Board& board, std::vector<float>& policyLogits, float& value) = 0;
};

// Material-count heuristic, used as a fallback when no neural net is available.
class HeuristicEvaluator : public Evaluator {
public:
    void evaluate(const Board& board, std::vector<float>& policyLogits, float& value) override {
        policyLogits.assign(4096, 0.0f);  // uniform prior; MCTS masks to legal moves

        int white = 0, black = 0;
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                Piece p = board.pieceAt(r, c);
                if (p.isEmpty()) continue;
                if (p.color == Color::White) white += pieceValue(p.type);
                else black += pieceValue(p.type);
            }
        }
        int diff = white - black;                       // >0 => white ahead
        float fromStm = (board.sideToMove() == Color::White)
                            ? static_cast<float>(diff)
                            : -static_cast<float>(diff);
        value = std::tanh(fromStm / 1200.0f);
    }

private:
    static int pieceValue(PieceType t) {
        switch (t) {
            case PieceType::Pawn:   return 100;
            case PieceType::Knight: return 320;
            case PieceType::Bishop: return 330;
            case PieceType::Rook:   return 500;
            case PieceType::Queen:  return 900;
            default:                return 0;
        }
    }
};

} // namespace Chess
