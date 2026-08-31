"""
Export a trained ChessNet checkpoint to TorchScript (.pt) for libtorch.

Usage:
  python export.py --checkpoint chessnet.pt --out chessnet_traced.pt

The exported module takes a float32 tensor of shape (N, 18, 8, 8) and returns
(policy_logits [N, 4096], value [N, 1]). The C++ side loads it with torch::jit::load.
"""

from __future__ import annotations

import argparse

import torch

from chessnet import ChessNet, N_PLANES, POLICY_SIZE


def main() -> None:
    p = argparse.ArgumentParser(description="Export ChessNet to TorchScript.")
    p.add_argument("--checkpoint", required=True, help="path to the .pt checkpoint from train.py")
    p.add_argument("--out", default="chessnet_scripted.pt", help="output TorchScript path")
    p.add_argument("--channels", type=int, default=256, help="override network width (if checkpoint lacks metadata)")
    p.add_argument("--blocks", type=int, default=6, help="override network depth (if checkpoint lacks metadata)")
    args = p.parse_args()

    ckpt = torch.load(args.checkpoint, map_location="cpu", weights_only=False)
    if isinstance(ckpt, dict) and "state_dict" in ckpt:
        state_dict = ckpt["state_dict"]
        channels = ckpt.get("channels", args.channels)
        blocks = ckpt.get("blocks", args.blocks)
    else:
        state_dict = ckpt
        channels = args.channels
        blocks = args.blocks

    model = ChessNet(channels=channels, blocks=blocks)
    model.load_state_dict(state_dict)
    model.eval()

    scripted = torch.jit.script(model)
    scripted.save(args.out)
    print(f"Saved TorchScript model to {args.out} "
          f"(channels={channels}, blocks={blocks}, input={N_PLANES} planes, policy={POLICY_SIZE})")

    # Sanity check: one random forward pass through the scripted module.
    with torch.no_grad():
        x = torch.zeros((1, N_PLANES, 8, 8), dtype=torch.float32)
        policy, value = scripted(x)
        print(f"Smoke test: policy shape={tuple(policy.shape)}, value shape={tuple(value.shape)}")
        assert policy.shape == (1, POLICY_SIZE)
        assert value.shape == (1, 1)


if __name__ == "__main__":
    main()
