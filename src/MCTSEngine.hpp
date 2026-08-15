#pragma once

#include "Engine.hpp"
#include "Evaluator.hpp"
#include "NeuralNet.hpp"
#include <memory>
#include <vector>

namespace Chess {

// Monte-Carlo tree search over a pluggable Evaluator (LCZero-style: the
// evaluator is the neural net; MCTS just does the search).
class MCTSEngine : public Engine {
public:
    MCTSEngine(std::shared_ptr<Evaluator> evaluator, int iterations = 200, float cPuct = 2.5f);

    bool isAvailable() const override;
    bool findBestMove(const Board& board, int depth, Move& outMove) override;

private:
    struct Node {
        Move move;                      // move that led to this node (invalid for root)
        Node* parent = nullptr;
        std::vector<std::unique_ptr<Node>> children;
        float prior = 0.f;
        int visits = 0;
        float totalValue = 0.f;
        float q() const { return visits ? totalValue / visits : 0.f; }
    };

    std::shared_ptr<Evaluator> evaluator_;
    int iterations_;
    float cPuct_;

    std::unique_ptr<Node> root_;

    Node* select(Node* node, Board& board) const;
    float expandAndEvaluate(Node* node, Board& board) const;
    static void backprop(Node* node, float value);
};

} // namespace Chess
