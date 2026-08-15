#include "MCTSEngine.hpp"
#include "MoveValidator.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace Chess {

MCTSEngine::MCTSEngine(std::shared_ptr<Evaluator> evaluator, int iterations, float cPuct)
    : evaluator_(std::move(evaluator)), iterations_(iterations), cPuct_(cPuct) {}

bool MCTSEngine::isAvailable() const {
    return evaluator_ != nullptr;
}

bool MCTSEngine::findBestMove(const Board& board, int /*depth*/, Move& outMove) {
    if (!evaluator_) return false;

    root_ = std::make_unique<Node>();

    for (int i = 0; i < iterations_; ++i) {
        Board sim = board;
        Node* leaf = select(root_.get(), sim);
        float value = expandAndEvaluate(leaf, sim);
        backprop(leaf, value);
    }

    // Pick the most-visited move.
    Node* best = nullptr;
    int bestVisits = -1;
    for (auto& child : root_->children) {
        if (child->visits > bestVisits) {
            bestVisits = child->visits;
            best = child.get();
        }
    }

    if (!best) return false;
    outMove = best->move;
    return true;
}

MCTSEngine::Node* MCTSEngine::select(Node* node, Board& board) const {
    while (!node->children.empty()) {
        Node* best = nullptr;
        float bestScore = -std::numeric_limits<float>::infinity();
        for (auto& child : node->children) {
            // PUCT. child->q() is from the child's side-to-move perspective, so
            // we negate it to express the value for the side at `node`.
            float u = cPuct_ * child->prior * std::sqrt(static_cast<float>(node->visits)) /
                      (1.0f + child->visits);
            float score = -child->q() + u;
            if (score > bestScore) {
                bestScore = score;
                best = child.get();
            }
        }
        node = best;
        applyMove(board, node->move, board.sideToMove());
    }
    return node;
}

float MCTSEngine::expandAndEvaluate(Node* node, Board& board) const {
    auto moves = MoveValidator::generateLegalMoves(board, board.sideToMove());

    if (moves.empty()) {
        // Terminal: checkmate (-1) or stalemate/draw (0) from side-to-move's view.
        return board.isInCheck(board.sideToMove()) ? -1.0f : 0.0f;
    }

    std::vector<float> logits;
    float value = 0.f;
    evaluator_->evaluate(board, logits, value);

    // Deduplicate moves by policy index (promotion variants share from/to; the
    // first generated is the queen promotion, which matches the encoding).
    std::unordered_map<int, bool> seen;
    std::vector<Move> uniq;
    std::vector<int> idxs;
    for (const auto& m : moves) {
        int idx = NeuralNet::moveToIndex(m);
        if (seen.find(idx) != seen.end()) continue;
        seen[idx] = true;
        uniq.push_back(m);
        idxs.push_back(idx);
    }

    // Masked softmax of the policy over the legal move indices.
    float maxLogit = -std::numeric_limits<float>::infinity();
    for (int idx : idxs) {
        maxLogit = std::max(maxLogit, logits[idx]);
    }
    float sum = 0.f;
    std::vector<float> exps(idxs.size());
    for (size_t i = 0; i < idxs.size(); ++i) {
        exps[i] = std::exp(logits[idxs[i]] - maxLogit);
        sum += exps[i];
    }

    for (size_t i = 0; i < idxs.size(); ++i) {
        auto child = std::make_unique<Node>();
        child->move = uniq[i];
        child->parent = node;
        child->prior = (sum > 0.f) ? exps[i] / sum : 1.0f / static_cast<float>(idxs.size());
        node->children.push_back(std::move(child));
    }

    return value;
}

void MCTSEngine::backprop(Node* node, float value) {
    while (node) {
        node->visits += 1;
        node->totalValue += value;   // value is from node's side-to-move perspective
        value = -value;              // flip for the parent
        node = node->parent;
    }
}

} // namespace Chess
