# Training side (PyTorch)

This directory is the **training** half of the train/inference split:

- **Python + PyTorch** here for training and TorchScript export.
- **C++ + libtorch + MCTS** (future) for inference, loading the exported model.

## Files

| File | Purpose |
|------|---------|
| `chessnet.py` | Board encoding, move indexing, and the `ChessNet` model |
| `train.py` | Supervised training from PGN games |
| `export.py` | Export a checkpoint to TorchScript for libtorch |
| `synthetic_pgn.py` | Generate a small random-games PGN for smoke testing |
| `requirements.txt` | Python dependencies |

## Setup

```bash
pip install -r requirements.txt
```

For GPU training install the CUDA build of PyTorch (see pytorch.org).

## Quick smoke test (no real data)

```bash
python synthetic_pgn.py 200 random_games.pgn
python train.py --pgn random_games.pgn --max-games 200 --channels 32 --blocks 2 --epochs 1 --out chessnet.pt
python export.py --checkpoint chessnet.pt --out chessnet_scripted.pt
```

## Real training

Download a Lichess standard database (one month is ~1-3 GB compressed PGN) from
https://database.lichess.org/ and point `train.py` at it:

```bash
python train.py --pgn lichess_db_standard_rated_2024-01.pgn \
    --max-games 50000 --max-samples 1000000 --epochs 3 \
    --channels 256 --blocks 6 --batch-size 512 --device cuda --out chessnet.pt
```

`--max-samples` bounds RAM usage; raise it on a machine with enough memory.

## Export for C++

```bash
python export.py --checkpoint chessnet.pt --out chessnet_scripted.pt
```

The result is a TorchScript module loadable with `torch::jit::load`.

---

# Shared encoding spec (Python <-> C++ contract)

The C++ inference engine **must** reproduce this exactly, or the exported model
will read garbage. Keep this section as the source of truth.

## Board input: 18 planes of 8x8 float32

| Channel | Meaning |
|--------:|---------|
| 0–5 | White Pawn, Knight, Bishop, Rook, Queen, King (1.0 where occupied) |
| 6–11 | Black Pawn, Knight, Bishop, Rook, Queen, King |
| 12 | Side to move (1.0 = white, 0.0 = black) |
| 13 | White kingside castling right (1/0) |
| 14 | White queenside castling right (1/0) |
| 15 | Black kingside castling right (1/0) |
| 16 | Black queenside castling right (1/0) |
| 17 | En passant target square (one-hot; all zero if none) |

## Square index (0–63)

```
index = row * 8 + col
row 0 = rank 8 (top of the board as White sees it)
col 0 = file a
```

This matches the C++ `Square{row, col}` layout (`row 0 == rank 8`). In
python-chess a square `s` (a1=0 … h8=63) converts via
`index = (7 - rank) * 8 + file` where `rank = s // 8`, `file = s % 8`.

## Policy: 4096 logits

```
policy_index = from_index * 64 + to_index
```

A move is identified by its from/to squares; a pawn reaching the last rank is
treated as promoting to a queen (underpromotion is not represented yet).

## Value

`tanh` output in `[-1, 1]` from the perspective of the side to move:
`+1` win, `-1` loss, `0` draw.

## Model I/O

- Input: float32 tensor `(N, 18, 8, 8)`.
- Output: `(policy_logits (N, 4096), value (N, 1))`.
