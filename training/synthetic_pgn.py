"""
Generate a small PGN of random self-play games for smoke-testing the pipeline
without downloading a real database.

Usage:
  python synthetic_pgn.py 200 random_games.pgn
"""

from __future__ import annotations

import random
import sys

import chess
import chess.pgn


def random_game(max_plies: int = 400) -> chess.Board:
    board = chess.Board()
    for _ in range(max_plies):
        moves = list(board.legal_moves)
        if not moves or board.is_game_over():
            break
        board.push(random.choice(moves))
    return board


def main() -> None:
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 200
    out = sys.argv[2] if len(sys.argv) > 2 else "random_games.pgn"

    with open(out, "w", encoding="utf-8") as f:
        for _ in range(n):
            board = random_game()
            game = chess.pgn.Game()
            game.headers["Result"] = board.result()
            node = game
            for move in board.move_stack:
                node = node.add_variation(move)
            print(game, file=f, end="\n\n")

    print(f"Wrote {n} random games to {out}")


if __name__ == "__main__":
    main()
