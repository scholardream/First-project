#include "TorchEvaluator.hpp"

#ifdef CHESS_WITH_LIBTORCH

#include "NeuralNet.hpp"
#include <torch/script.h>

namespace Chess {

TorchEvaluator::TorchEvaluator(const std::string& modelPath, bool /*useCuda*/) {
    // CPU inference only. The network is tiny (16M params, 8x8 input), so a CPU
    // forward pass is a few ms — plenty fast for MCTS. For a CUDA libtorch
    // build, re-add a torch::cuda::is_available() branch here.
    device_ = torch::kCPU;
    module_ = torch::jit::load(modelPath);
    module_.to(device_);
    module_.eval();
}

void TorchEvaluator::evaluate(const Board& board, std::vector<float>& policyLogits, float& value) {
    auto planes = NeuralNet::encodeBoard(board);

    auto input = torch::from_blob(planes.data(),
                                  {1, NeuralNet::PLANES, NeuralNet::BOARD_SIZE, NeuralNet::BOARD_SIZE},
                                  torch::kFloat32)
                     .clone()
                     .to(device_);

    std::vector<torch::jit::IValue> inputs{input};
    auto outputs = module_.forward(inputs).toTuple();

    auto policy = outputs->elements()[0].toTensor().to(torch::kCPU).contiguous();
    auto val = outputs->elements()[1].toTensor().to(torch::kCPU).contiguous();

    policyLogits.assign(policy.data_ptr<float>(),
                        policy.data_ptr<float>() + NeuralNet::POLICY_SIZE);
    value = val.item<float>();
}

} // namespace Chess

#endif // CHESS_WITH_LIBTORCH
