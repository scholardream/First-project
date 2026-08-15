"""
Chess network: board encoding, move indexing, and the PyTorch model.

This module is the *contract* between the Python training side and the future
C++ inference side (libtorch + MCTS). The encoding below must be reproduced
byte-for-byte in C++ so a TorchScript model exported from here reads the same
inputs there.

Input representation (18 planes, each 8x8, float32):
  channels  0.. 5 : white Pawn, Knight, Bishop, Rook, Queen, King (one-hot occupancy)
  channels  6..11 : black Pawn, Knight, Bishop, Rook, Queen, King
  channel  12     : side to move (1.0 = white, 0.0 = black)
  channel  13     : white kingside castling right (1/0)
  channel  14     : white queenside castling right (1/0)
  channel  15     : black kingside castling right (1/0)
  channel  16     : black queenside castling right (1/0)
  channel  17     : en passant target square (one-hot; all zeros if none)

Square index convention (0..63): index = row * 8 + col, where row 0 = rank 8
(the top of the board as White sees it) and col 0 = file a. This matches the
C++ Board's Square{row, col} layout.

Policy representation (4096 logits): index = from_square * 64 + to_square.
Promotion is folded in as "promote to queen" (the from/to pair identifies the
move; a pawn reaching the last rank promotes to a queen). Underpromotion can be
added later by widening the policy head.

Value representation: tanh output in [-1, 1] from the perspective of the side
to move (+1 win, -1 loss, 0 draw).
"""

from __future__ import annotations

import chess
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

N_PLANES = 18
BOARD_SIZE = 8
POLICY_SIZE = 64 * 64  # 4096

# Channel offsets for each piece type.
_WHITE_CHANNEL = {
    chess.PAWN: 0,
    chess.KNIGHT: 1,
    chess.BISHOP: 2,
    chess.ROOK: 3,
    chess.QUEEN: 4,
    chess.KING: 5,
}
_BLACK_CHANNEL = {
    chess.PAWN: 6,
    chess.KNIGHT: 7,
    chess.BISHOP: 8,
    chess.ROOK: 9,
    chess.QUEEN: 10,
    chess.KING: 11,
}


def sq_to_index(sq: int) -> int:
    """Map a python-chess square (0=a1 .. 63=h8) to our plane index (row0=rank8)."""
    rank = chess.square_rank(sq)  # 0 = rank 1
    file = chess.square_file(sq)  # 0 = file a
    return (7 - rank) * 8 + file


def index_to_sq(index: int) -> int:
    """Inverse of sq_to_index (returns a python-chess square)."""
    row = index // 8
    col = index % 8
    return chess.square(col, 7 - row)  # chess.square(file, rank)


def board_to_tensor(board: chess.Board) -> np.ndarray:
    """Encode a position as a (18, 8, 8) float32 array."""
    planes = np.zeros((N_PLANES, BOARD_SIZE, BOARD_SIZE), dtype=np.float32)

    for sq in chess.SQUARES:
        piece = board.piece_at(sq)
        if piece is None:
            continue
        idx = sq_to_index(sq)
        row, col = idx // 8, idx % 8
        if piece.color == chess.WHITE:
            channel = _WHITE_CHANNEL[piece.piece_type]
        else:
            channel = _BLACK_CHANNEL[piece.piece_type]
        planes[channel, row, col] = 1.0

    planes[12, :, :] = 1.0 if board.turn == chess.WHITE else 0.0
    planes[13, :, :] = 1.0 if board.has_kingside_castling_rights(chess.WHITE) else 0.0
    planes[14, :, :] = 1.0 if board.has_queenside_castling_rights(chess.WHITE) else 0.0
    planes[15, :, :] = 1.0 if board.has_kingside_castling_rights(chess.BLACK) else 0.0
    planes[16, :, :] = 1.0 if board.has_queenside_castling_rights(chess.BLACK) else 0.0

    if board.ep_square is not None:
        idx = sq_to_index(board.ep_square)
        planes[17, idx // 8, idx % 8] = 1.0

    return planes


def move_to_index(move: chess.Move) -> int:
    """Map a move to its policy index (from * 64 + to). Promotion -> queen."""
    return sq_to_index(move.from_square) * 64 + sq_to_index(move.to_square)


def index_to_move(index: int) -> tuple[int, int]:
    """Map a policy index back to (from_square, to_square) in python-chess coords."""
    from_idx = index // 64
    to_idx = index % 64
    return index_to_sq(from_idx), index_to_sq(to_idx)


class ResidualBlock(nn.Module):
    def __init__(self, channels: int):
        super().__init__()
        self.conv1 = nn.Conv2d(channels, channels, 3, padding=1, bias=False)
        self.bn1 = nn.BatchNorm2d(channels)
        self.conv2 = nn.Conv2d(channels, channels, 3, padding=1, bias=False)
        self.bn2 = nn.BatchNorm2d(channels)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        y = F.relu(self.bn1(self.conv1(x)))
        y = self.bn2(self.conv2(y))
        return F.relu(x + y)


class ChessNet(nn.Module):
    """A small AlphaZero-style dual-head residual network."""

    def __init__(self, in_planes: int = N_PLANES, channels: int = 256, blocks: int = 6,
                 policy_size: int = POLICY_SIZE):
        super().__init__()
        self.channels = channels
        self.blocks = blocks

        self.conv_input = nn.Conv2d(in_planes, channels, 3, padding=1, bias=False)
        self.bn_input = nn.BatchNorm2d(channels)
        self.res_blocks = nn.Sequential(*[ResidualBlock(channels) for _ in range(blocks)])

        # Policy head -> logits over the 4096-move space.
        self.policy_conv = nn.Conv2d(channels, 32, 1, bias=False)
        self.policy_bn = nn.BatchNorm2d(32)
        self.policy_fc = nn.Linear(32 * 8 * 8, policy_size)

        # Value head -> scalar in [-1, 1].
        self.value_conv = nn.Conv2d(channels, 32, 1, bias=False)
        self.value_bn = nn.BatchNorm2d(32)
        self.value_fc1 = nn.Linear(32 * 8 * 8, 256)
        self.value_fc2 = nn.Linear(256, 1)

    def forward(self, x: torch.Tensor):
        x = F.relu(self.bn_input(self.conv_input(x)))
        x = self.res_blocks(x)

        p = F.relu(self.policy_bn(self.policy_conv(x)))
        p = p.view(p.size(0), -1)
        policy = self.policy_fc(p)

        v = F.relu(self.value_bn(self.value_conv(x)))
        v = v.view(v.size(0), -1)
        v = F.relu(self.value_fc1(v))
        value = torch.tanh(self.value_fc2(v))

        return policy, value


if __name__ == "__main__":
    # Encoding sanity checks (run with: python chessnet.py).
    board = chess.Board()

    # Square round-trip over the whole board.
    for sq in chess.SQUARES:
        assert index_to_sq(sq_to_index(sq)) == sq, sq
    print("square round-trip: OK")

    t = board_to_tensor(board)
    assert t.shape == (N_PLANES, 8, 8), t.shape
    # White pawns on rank 2 -> our row 6.
    assert t[0, 6, :].sum() == 8, t[0, 6, :]
    # Black pawns on rank 7 -> our row 1.
    assert t[6, 1, :].sum() == 8
    # Side to move = white.
    assert t[12, 0, 0] == 1.0
    print("starting position encoding: OK")

    # e2e4 -> from e2 (row6,col4 => 6*8+4=52), to e4 (row4,col4 => 4*8+4=36).
    e2e4 = chess.Move.from_uci("e2e4")
    assert move_to_index(e2e4) == 52 * 64 + 36, move_to_index(e2e4)
    board.push(e2e4)
    # After e2e4, en passant target is e3 (rank3,file4 => row5,col4 => 44).
    assert board.ep_square is not None and sq_to_index(board.ep_square) == 44
    t2 = board_to_tensor(board)
    assert t2[17, 5, 4] == 1.0
    print("move indexing + en passant: OK")

    model = ChessNet(channels=32, blocks=2)
    x = torch.from_numpy(np.stack([t, t2])).float()  # batch of 2
    policy, value = model(x)
    assert policy.shape == (2, POLICY_SIZE), policy.shape
    assert value.shape == (2, 1), value.shape
    print("model forward: OK")
