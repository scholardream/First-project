"""
Supervised training of ChessNet from PGN games (e.g. a Lichess database).

Each position in a game becomes one sample:
  - input  : board_to_tensor(position)
  - policy : the move actually played (as a 4096-move index)
  - value  : the game result from the side-to-move's perspective (+1/-1/0)

Loss = cross_entropy(policy) + value_weight * mse(value, result).

Example:
  python train.py --pgn lichess_db_standard_rated_2024-01.pgn \
      --max-games 50000 --max-samples 1000000 --epochs 3 --out chessnet.pt
"""

from __future__ import annotations

import argparse
import os

import chess
import chess.pgn
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

from chessnet import ChessNet, board_to_tensor, move_to_index, N_PLANES, POLICY_SIZE


def result_to_value(result: str, turn: chess.Color) -> float:
    """Game result as a value for the side to move (+1 win / -1 loss / 0 draw)."""
    if result in ("1/2-1/2", "*"):
        return 0.0
    winner = chess.WHITE if result == "1-0" else chess.BLACK
    return 1.0 if turn == winner else -1.0


def iter_samples(pgn_path: str, max_games: int, max_samples: int):
    """Yield (planes, policy_index, value) tuples from a PGN file."""
    produced = 0
    games = 0
    with open(pgn_path, encoding="utf-8", errors="replace") as f:
        while games < max_games and produced < max_samples:
            game = chess.pgn.read_game(f)
            if game is None:
                break
            games += 1

            result = game.headers.get("Result", "*")
            if result not in ("1-0", "0-1", "1/2-1/2"):
                continue  # skip unfinished/unknown games

            board = game.board()
            for move in game.mainline_moves():
                planes = board_to_tensor(board)
                idx = move_to_index(move)
                value = result_to_value(result, board.turn)
                yield planes, idx, value
                produced += 1
                if produced >= max_samples:
                    return
                board.push(move)


def main() -> None:
    p = argparse.ArgumentParser(description="Train ChessNet from PGN games.")
    p.add_argument("--pgn", required=True, help="input PGN file")
    p.add_argument("--max-games", type=int, default=100000)
    p.add_argument("--max-samples", type=int, default=1000000)
    p.add_argument("--epochs", type=int, default=3)
    p.add_argument("--batch-size", type=int, default=512)
    p.add_argument("--lr", type=float, default=1e-3)
    p.add_argument("--value-weight", type=float, default=0.01)
    p.add_argument("--channels", type=int, default=256)
    p.add_argument("--blocks", type=int, default=6)
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--out", default="chessnet.pt", help="checkpoint path")
    p.add_argument("--device", default="auto", choices=["auto", "cpu", "cuda"])
    args = p.parse_args()

    torch.manual_seed(args.seed)
    np.random.seed(args.seed)

    print("Loading samples ...")
    samples = list(iter_samples(args.pgn, args.max_games, args.max_samples))
    if not samples:
        print("No samples loaded. Check --pgn and the game results.")
        return
    print(f"Loaded {len(samples)} samples.")

    X = np.stack([s[0] for s in samples]).astype(np.float32)          # (N,18,8,8)
    Yp = np.asarray([s[1] for s in samples], dtype=np.int64)          # (N,)
    Yv = np.asarray([s[2] for s in samples], dtype=np.float32)[:, None]  # (N,1)
    print(f"X {X.shape}, memory ~{X.nbytes / 1e6:.1f} MB")

    device = args.device
    if device == "auto":
        device = "cuda" if torch.cuda.is_available() else "cpu"
    print(f"Device: {device}")

    model = ChessNet(channels=args.channels, blocks=args.blocks).to(device)
    optimizer = torch.optim.Adam(model.parameters(), lr=args.lr, weight_decay=1e-4)
    policy_loss = nn.CrossEntropyLoss()

    # Mixed precision (fp16 on tensor cores) when training on CUDA.
    use_amp = (device == "cuda")
    scaler = torch.amp.GradScaler(device="cuda") if use_amp else None

    n = X.shape[0]
    n_val = max(1, n // 10)
    n_train = n - n_val
    perm = np.random.permutation(n)
    train_idx = perm[:n_train]
    val_idx = perm[n_train:]

    Xv = torch.from_numpy(X[val_idx]).to(device)
    Ypv = torch.from_numpy(Yp[val_idx]).to(device)
    Yvv = torch.from_numpy(Yv[val_idx]).to(device)

    for epoch in range(1, args.epochs + 1):
        model.train()
        order = np.random.permutation(train_idx)
        tot = tot_p = tot_v = 0.0
        n_batches = 0
        for i in range(0, order.shape[0], args.batch_size):
            batch = order[i:i + args.batch_size]
            xb = torch.from_numpy(X[batch]).to(device)
            yp = torch.from_numpy(Yp[batch]).to(device)
            yv = torch.from_numpy(Yv[batch]).to(device)

            with torch.amp.autocast(device_type="cuda", dtype=torch.float16, enabled=use_amp):
                policy_logits, value = model(xb)
                p_loss = policy_loss(policy_logits, yp)
                v_loss = F.mse_loss(value, yv)
                loss = p_loss + args.value_weight * v_loss

            optimizer.zero_grad()
            if scaler is not None:
                scaler.scale(loss).backward()
                scaler.step(optimizer)
                scaler.update()
            else:
                loss.backward()
                optimizer.step()

            tot += loss.item()
            tot_p += p_loss.item()
            tot_v += v_loss.item()
            n_batches += 1

        # Validation: policy accuracy + value loss.
        model.eval()
        with torch.no_grad():
            policy_logits, value = model(Xv)
            acc = (policy_logits.argmax(dim=1) == Ypv).float().mean().item()
            vv = F.mse_loss(value, Yvv).item()

        print(f"epoch {epoch}/{args.epochs} "
              f"loss={tot / n_batches:.4f} policy={tot_p / n_batches:.4f} value={tot_v / n_batches:.4f} "
              f"| val_acc={acc:.4f} val_value={vv:.4f}")

    torch.save({
        "state_dict": model.state_dict(),
        "channels": args.channels,
        "blocks": args.blocks,
        "policy_size": POLICY_SIZE,
        "in_planes": N_PLANES,
    }, args.out)
    print(f"Saved checkpoint to {args.out}")


if __name__ == "__main__":
    main()
