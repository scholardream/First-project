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

} // namespace NeuralNet
} // namespace Chess
