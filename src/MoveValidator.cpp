#include "MoveValidator.hpp"
#include <cstdlib>

namespace Chess {

std::vector<Move> MoveValidator::generatePseudoLegalMoves(const Board& board, Color side) {
    std::vector<Move> moves;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Square sq{r, c};
            Piece p = board.pieceAt(sq);
            if (p.isEmpty() || p.color != side) continue;
            switch (p.type) {
                case PieceType::Pawn:   addPawnMoves(moves, board, sq, side); break;
                case PieceType::Knight: addKnightMoves(moves, board, sq); break;
                case PieceType::Bishop: addBishopMoves(moves, board, sq); break;
                case PieceType::Rook:   addRookMoves(moves, board, sq); break;
                case PieceType::Queen:  addQueenMoves(moves, board, sq); break;
                case PieceType::King:   addKingMoves(moves, board, sq);
                                        addCastlingMoves(moves, board, sq, side); break;
                default: break;
            }
        }
    }

    // Crazyhouse: pieces in hand can be dropped onto empty squares.
    if (board.isCrazyhouse()) {
        addDropMoves(moves, board, side);
    }

    return moves;
}

std::vector<Move> MoveValidator::generateLegalMoves(const Board& board, Color side) {
    auto pseudo = generatePseudoLegalMoves(board, side);
    std::vector<Move> legal;
    for (const auto& mv : pseudo) {
        if (isLegalMove(board, mv, side)) {
            legal.push_back(mv);
        }
    }
    return legal;
}

bool MoveValidator::isLegalMove(const Board& board, const Move& move, Color side) {
    // Crazyhouse drop: place the piece and verify the king is not left in check.
    if (move.isDrop()) {
        Board test = board;
        test.removeFromHand(side, move.dropped);
        test.setPiece(move.to, Piece{move.dropped, side});
        return !test.isInCheck(side);
    }

    Piece moving = board.pieceAt(move.from);
    if (moving.isEmpty() || moving.color != side) return false;
    Piece captured = board.pieceAt(move.to);

    // Kings are never captured: checkmate ends the game before that can happen.
    if (captured.type == PieceType::King) return false;

    // Make a copy to test
    Board test = board;
    test.makeMove(move);

    // If it was a king move, update king square manually in test (makeMove is naive)
    // Actually makeMove just copies piece, so king square is correct.

    // En passant capture: remove the pawn
    if (moving.type == PieceType::Pawn && move.to == board.enPassantTarget()) {
        int epRow = (side == Color::White) ? move.to.row + 1 : move.to.row - 1;
        test.setPiece(Square{epRow, move.to.col}, Piece{});
    }

    // Check if our king is under attack after the move
    return !test.isInCheck(side);
}

// ---------- Piece move generators ----------

static bool sameColor(Piece a, Piece b) {
    return !a.isEmpty() && !b.isEmpty() && a.color == b.color;
}

void MoveValidator::addPawnMoves(std::vector<Move>& moves, const Board& board, Square from, Color side) {
    int dir = (side == Color::White) ? -1 : 1;
    int startRow = (side == Color::White) ? 6 : 1;
    int promoRow = (side == Color::White) ? 0 : 7;

    // Single push
    Square to{from.row + dir, from.col};
    if (to.valid() && board.pieceAt(to).isEmpty()) {
        if (to.row == promoRow) {
            for (auto pt : {PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight}) {
                moves.push_back(Move{from, to, pt});
            }
        } else {
            moves.push_back(Move{from, to});
        }
    }

    // Double push
    if (from.row == startRow) {
        Square to2{from.row + 2 * dir, from.col};
        Square mid{from.row + dir, from.col};
        if (to2.valid() && board.pieceAt(mid).isEmpty() && board.pieceAt(to2).isEmpty()) {
            moves.push_back(Move{from, to2});
        }
    }

    // Captures
    for (int dc : {-1, 1}) {
        Square cap{from.row + dir, from.col + dc};
        if (!cap.valid()) continue;
        Piece target = board.pieceAt(cap);
        // Normal capture
        if (!target.isEmpty() && target.color != side) {
            if (cap.row == promoRow) {
                for (auto pt : {PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight}) {
                    moves.push_back(Move{from, cap, pt});
                }
            } else {
                moves.push_back(Move{from, cap});
            }
        }
        // En passant
        if (cap == board.enPassantTarget()) {
            moves.push_back(Move{from, cap});
        }
    }
}

void MoveValidator::addKnightMoves(std::vector<Move>& moves, const Board& board, Square from) {
    const int deltas[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
    for (auto& d : deltas) {
        Square to{from.row + d[0], from.col + d[1]};
        if (to.valid() && !sameColor(board.pieceAt(from), board.pieceAt(to))) {
            moves.push_back(Move{from, to});
        }
    }
}

static void addRayMoves(std::vector<Move>& moves, const Board& board, Square from,
                        const std::vector<std::pair<int,int>>& dirs) {
    for (auto& d : dirs) {
        int r = from.row + d.first;
        int c = from.col + d.second;
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            Square to{r, c};
            Piece target = board.pieceAt(to);
            if (target.isEmpty()) {
                moves.push_back(Move{from, to});
            } else {
                if (!sameColor(board.pieceAt(from), target)) {
                    moves.push_back(Move{from, to});
                }
                break;
            }
            r += d.first;
            c += d.second;
        }
    }
}

void MoveValidator::addBishopMoves(std::vector<Move>& moves, const Board& board, Square from) {
    addRayMoves(moves, board, from, {{-1,-1},{-1,1},{1,-1},{1,1}});
}

void MoveValidator::addRookMoves(std::vector<Move>& moves, const Board& board, Square from) {
    addRayMoves(moves, board, from, {{-1,0},{1,0},{0,-1},{0,1}});
}

void MoveValidator::addQueenMoves(std::vector<Move>& moves, const Board& board, Square from) {
    addBishopMoves(moves, board, from);
    addRookMoves(moves, board, from);
}

void MoveValidator::addKingMoves(std::vector<Move>& moves, const Board& board, Square from) {
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            Square to{from.row + dr, from.col + dc};
            if (to.valid() && !sameColor(board.pieceAt(from), board.pieceAt(to))) {
                moves.push_back(Move{from, to});
            }
        }
    }
}

void MoveValidator::addCastlingMoves(std::vector<Move>& moves, const Board& board, Square from, Color side) {
    if (board.pieceAt(from).type != PieceType::King) return;
    int row = (side == Color::White) ? 7 : 0;
    if (from.row != row || from.col != 4) return;
    if (board.isInCheck(side)) return;

    // Kingside: squares between king and rook must be empty and the rook must still be present.
    if (board.canCastleKingside(side)) {
        Piece rook = board.pieceAt(row, 7);
        if (rook.type == PieceType::Rook && rook.color == side &&
            board.pieceAt(row, 5).isEmpty() && board.pieceAt(row, 6).isEmpty()) {
            // Check if squares are attacked
            Board test = board;
            test.makeMove(Move{from, Square{row, 5}});
            if (!test.isInCheck(side)) {
                test.makeMove(Move{Square{row, 5}, Square{row, 6}});
                if (!test.isInCheck(side)) {
                    moves.push_back(Move{from, Square{row, 6}});
                }
            }
        }
    }
    // Queenside: squares between king and rook must be empty and the rook must still be present.
    if (board.canCastleQueenside(side)) {
        Piece rook = board.pieceAt(row, 0);
        if (rook.type == PieceType::Rook && rook.color == side &&
            board.pieceAt(row, 1).isEmpty() && board.pieceAt(row, 2).isEmpty() && board.pieceAt(row, 3).isEmpty()) {
            Board test = board;
            test.makeMove(Move{from, Square{row, 3}});
            if (!test.isInCheck(side)) {
                test.makeMove(Move{Square{row, 3}, Square{row, 2}});
                if (!test.isInCheck(side)) {
                    moves.push_back(Move{from, Square{row, 2}});
                }
            }
        }
    }
}

void MoveValidator::addDropMoves(std::vector<Move>& moves, const Board& board, Color side) {
    const PieceType types[5] = {PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
                                PieceType::Rook, PieceType::Queen};
    for (PieceType t : types) {
        if (board.piecesInHand(side, t) <= 0) continue;
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                if (!board.pieceAt(r, c).isEmpty()) continue;
                // Pawns cannot be dropped on the first or last rank.
                if (t == PieceType::Pawn && (r == 0 || r == 7)) continue;
                Move m;
                m.from = Square{-1, -1};
                m.to = Square{r, c};
                m.dropped = t;
                moves.push_back(m);
            }
        }
    }
}

} // namespace Chess
