#pragma once

#include "Evaluator.hpp"
#include <string>

#ifdef CHESS_WITH_LIBTORCH
#include <torch/script.h>
#endif

namespace Chess {

#ifdef CHESS_WITH_LIBTORCH

// Neural-net evaluator backed by a TorchScript model exported from training/export.py.
class TorchEvaluator : public Evaluator {
public:
    explicit TorchEvaluator(const std::string& modelPath, bool useCuda = true);

    void evaluate(const Board& board, std::vector<float>& policyLogits, float& value) override;

private:
    torch::jit::script::Module module_;
    torch::Device device_{torch::kCPU};
};

#endif // CHESS_WITH_LIBTORCH

} // namespace Chess
