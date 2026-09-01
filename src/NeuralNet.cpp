#include "NeuralNet.hpp"

namespace Chess {
namespace NeuralNet {

std::vector<float> encodeBoard(const Board& board) {
    std::vector<float> planes(PLANES * BOARD_SQUARES, 0.0f);

    auto setPlane = [&planes](int channel, int row, int col, float v) {
        planes[channel * BOARD_SQUARES + row * BOARD_SIZE + col] = v;
    };
    auto fillPlane = [&planes](int channel, float v) {
        for (int i = 0; i < BOARD_SQUARES; ++i) planes[channel * BOARD_SQUARES + i] = v;
    };

    // Piece planes: white Pawn..King = channels 0..5, black = 6..11.
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            Piece p = board.pieceAt(r, c);
            if (p.isEmpty()) continue;
            int channel = (p.color == Color::White ? 0 : 6) + (static_cast<int>(p.type) - 1);
            setPlane(channel, r, c, 1.0f);
        }
    }

    // Side to move.
    fillPlane(12, (board.sideToMove() == Color::White) ? 1.0f : 0.0f);
    // Castling rights.
    fillPlane(13, board.canCastleKingside(Color::White) ? 1.0f : 0.0f);
    fillPlane(14, board.canCastleQueenside(Color::White) ? 1.0f : 0.0f);
    fillPlane(15, board.canCastleKingside(Color::Black) ? 1.0f : 0.0f);
    fillPlane(16, board.canCastleQueenside(Color::Black) ? 1.0f : 0.0f);
    // En passant target (one-hot).
    Square ep = board.enPassantTarget();
    if (ep.valid()) {
        setPlane(17, ep.row, ep.col, 1.0f);
    }

    return planes;
}

std::vector<float> encodeCrazyhouseBoard(const Board& board) {
    std::vector<float> planes = encodeBoard(board);
    planes.resize(CRAZYHOUSE_PLANES * BOARD_SQUARES, 0.0f);

    // Pocket planes (channels 18..27): white P,N,B,R,Q then black P,N,B,R,Q.
    // Each plane is filled uniformly with the hand count normalized by 8.
    const PieceType order[5] = {PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
                                PieceType::Rook, PieceType::Queen};
    const Color colors[2] = {Color::White, Color::Black};

    int channel = PLANES;  // 18
    for (Color c : colors) {
        for (PieceType t : order) {
            float v = static_cast<float>(board.piecesInHand(c, t)) / 8.0f;
            for (int i = 0; i < BOARD_SQUARES; ++i) {
                planes[channel * BOARD_SQUARES + i] = v;
            }
            ++channel;
        }
    }
    return planes;
}

int moveToIndex(const Move& move) {
    int from = move.from.row * BOARD_SIZE + move.from.col;
    int to = move.to.row * BOARD_SIZE + move.to.col;
    return from * BOARD_SQUARES + to;
}

std::pair<Square, Square> indexToMove(int index) {
    int from = index / BOARD_SQUARES;
    int to = index % BOARD_SQUARES;
    return {Square{from / BOARD_SIZE, from % BOARD_SIZE},
            Square{to / BOARD_SIZE, to % BOARD_SIZE}};
}

int moveToCrazyhouseIndex(const Move& move) {
    if (move.isDrop()) {
        int pieceIdx = static_cast<int>(move.dropped) - 1;  // Pawn(1)->0 .. Queen(5)->4
        int to = move.to.row * BOARD_SIZE + move.to.col;
        return POLICY_SIZE + pieceIdx * BOARD_SQUARES + to;
    }
    return moveToIndex(move);
}

Move crazyhouseIndexToMove(int index) {
    if (index >= POLICY_SIZE) {
        int d = index - POLICY_SIZE;
        int pieceIdx = d / BOARD_SQUARES;
        int to = d % BOARD_SQUARES;
        Move m;
        m.from = Square{-1, -1};
        m.to = Square{to / BOARD_SIZE, to % BOARD_SIZE};
        m.dropped = static_cast<PieceType>(pieceIdx + 1);  // 0->Pawn .. 4->Queen
        return m;
    }
    auto [from, to] = indexToMove(index);
    Move m;
    m.from = from;
    m.to = to;
    return m;
}

} // namespace NeuralNet
} // namespace Chess
