#include "Board.hpp"
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace Chess {

char Piece::toChar() const {
    static const char whiteChars[] = {'.', 'P', 'N', 'B', 'R', 'Q', 'K'};
    static const char blackChars[] = {'.', 'p', 'n', 'b', 'r', 'q', 'k'};
    int idx = static_cast<int>(type);
    if (idx < 0 || idx > 6) return '.';
    return (color == Color::White) ? whiteChars[idx] : blackChars[idx];
}

Piece Piece::fromChar(char c) {
    Piece p;
    if (c == '.') { p.type = PieceType::None; return p; }
    p.color = std::isupper(c) ? Color::White : Color::Black;
    char lc = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    switch (lc) {
        case 'p': p.type = PieceType::Pawn; break;
        case 'n': p.type = PieceType::Knight; break;
        case 'b': p.type = PieceType::Bishop; break;
        case 'r': p.type = PieceType::Rook; break;
        case 'q': p.type = PieceType::Queen; break;
        case 'k': p.type = PieceType::King; break;
        default:  p.type = PieceType::None; break;
    }
    return p;
}

std::string Square::toNotation() const {
    if (!valid()) return "--";
    char file = static_cast<char>('a' + col);
    char rank = static_cast<char>('8' - row);
    return std::string{file, rank};
}

Square Square::fromNotation(const std::string& s) {
    Square sq;
    if (s.size() < 2) return sq;
    char file = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
    char rank = s[1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') return sq;
    sq.col = file - 'a';
    sq.row = '8' - rank;
    return sq;
}

// ---------- Board ----------

Board::Board() {
    resetToStartingPosition();
}

void Board::resetToStartingPosition() {
    const char* rows[8] = {
        "rnbqkbnr",
        "pppppppp",
        "........",
        "........",
        "........",
        "........",
        "PPPPPPPP",
        "RNBQKBNR"
    };
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            squares_[r][c] = Piece::fromChar(rows[r][c]);
        }
    }
    sideToMove_ = Color::White;
    epTarget_ = Square{-1, -1};
    whiteKingside_ = true;
    whiteQueenside_ = true;
    blackKingside_ = true;
    blackQueenside_ = true;
    halfmoveClock_ = 0;
    fullmoveNumber_ = 1;
}

bool Board::loadFromFEN(const std::string& fen) {
    std::istringstream iss(fen);
    std::string piecePlacement, activeColor, castling, enPassant;
    int halfmove = 0, fullmove = 1;
    if (!(iss >> piecePlacement >> activeColor >> castling >> enPassant >> halfmove >> fullmove)) {
        // Try without halfmove / fullmove
        std::istringstream iss2(fen);
        if (!(iss2 >> piecePlacement >> activeColor >> castling >> enPassant)) return false;
    }

    // Parse piece placement
    int row = 0, col = 0;
    for (char c : piecePlacement) {
        if (c == '/') {
            row++;
            col = 0;
            if (row > 7) return false;
        } else if (c >= '1' && c <= '8') {
            int empty = c - '0';
            for (int i = 0; i < empty; ++i) {
                if (col > 7) return false;
                squares_[row][col++] = Piece{};
            }
        } else {
            if (col > 7) return false;
            squares_[row][col++] = Piece::fromChar(c);
        }
    }

    sideToMove_ = (activeColor == "b") ? Color::Black : Color::White;
    whiteKingside_ = castling.find('K') != std::string::npos;
    whiteQueenside_ = castling.find('Q') != std::string::npos;
    blackKingside_ = castling.find('k') != std::string::npos;
    blackQueenside_ = castling.find('q') != std::string::npos;
    epTarget_ = (enPassant == "-") ? Square{-1, -1} : Square::fromNotation(enPassant);
    halfmoveClock_ = halfmove;
    fullmoveNumber_ = fullmove;
    return true;
}

std::string Board::toFEN() const {
    std::ostringstream oss;
    for (int r = 0; r < 8; ++r) {
        int emptyCount = 0;
        for (int c = 0; c < 8; ++c) {
            Piece p = squares_[r][c];
            if (p.isEmpty()) {
                emptyCount++;
            } else {
                if (emptyCount > 0) { oss << emptyCount; emptyCount = 0; }
                oss << p.toChar();
            }
        }
        if (emptyCount > 0) oss << emptyCount;
        if (r < 7) oss << '/';
    }
    oss << ' ' << (sideToMove_ == Color::White ? 'w' : 'b') << ' ';

    std::string castling;
    if (whiteKingside_) castling += 'K';
    if (whiteQueenside_) castling += 'Q';
    if (blackKingside_) castling += 'k';
    if (blackQueenside_) castling += 'q';
    oss << (castling.empty() ? "-" : castling) << ' ';
    oss << (epTarget_.valid() ? epTarget_.toNotation() : "-") << ' ';
    oss << halfmoveClock_ << ' ' << fullmoveNumber_;
    return oss.str();
}

Piece Board::pieceAt(Square sq) const {
    if (!sq.valid()) return Piece{};
    return squares_[sq.row][sq.col];
}

Piece Board::pieceAt(int row, int col) const {
    if (row < 0 || row > 7 || col < 0 || col > 7) return Piece{};
    return squares_[row][col];
}

void Board::setPiece(Square sq, Piece p) {
    if (sq.valid()) squares_[sq.row][sq.col] = p;
}

void Board::setPiece(int row, int col, Piece p) {
    if (row >= 0 && row < 8 && col >= 0 && col < 8) squares_[row][col] = p;
}

bool Board::makeMove(const Move& move) {
    if (!move.from.valid() || !move.to.valid()) return false;
    Piece p = pieceAt(move.from);
    if (p.isEmpty()) return false;
    squares_[move.to.row][move.to.col] = p;
    squares_[move.from.row][move.from.col] = Piece{};
    // TODO: handle promotion, castling, en passant
    return true;
}

void Board::undoMove(const Move& move, Piece captured) {
    Piece p = pieceAt(move.to);
    squares_[move.from.row][move.from.col] = p;
    squares_[move.to.row][move.to.col] = captured;
}

Square Board::kingSquare(Color c) const {
    for (int r = 0; r < 8; ++r) {
        for (int col = 0; col < 8; ++col) {
            Piece p = squares_[r][col];
            if (p.type == PieceType::King && p.color == c) {
                return Square{r, col};
            }
        }
    }
    return Square{-1, -1};
}

bool Board::isSquareAttacked(Square sq, Color by) const {
    // Check pawn attacks. A pawn of `by` attacks `sq` from one row "behind"
    // its own forward direction: white pawns attack upward, so a white pawn on
    // (sq.row + 1) attacks sq; black pawns on (sq.row - 1) attack sq.
    int pawnDir = (by == Color::White) ? 1 : -1;
    for (int dc : {-1, 1}) {
        int r = sq.row + pawnDir;
        int c = sq.col + dc;
        if (r >= 0 && r < 8 && c >= 0 && c < 8) {
            Piece p = squares_[r][c];
            if (p.type == PieceType::Pawn && p.color == by) return true;
        }
    }

    // Knight attacks
    const int knightMoves[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
    for (auto& d : knightMoves) {
        int r = sq.row + d[0], c = sq.col + d[1];
        if (r >= 0 && r < 8 && c >= 0 && c < 8) {
            Piece p = squares_[r][c];
            if (p.type == PieceType::Knight && p.color == by) return true;
        }
    }

    // King attacks
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int r = sq.row + dr, c = sq.col + dc;
            if (r >= 0 && r < 8 && c >= 0 && c < 8) {
                Piece p = squares_[r][c];
                if (p.type == PieceType::King && p.color == by) return true;
            }
        }
    }

    // Sliding attacks (rook/queen straight, bishop/queen diagonal)
    auto checkRay = [&](int dr, int dc, PieceType t1, PieceType t2) -> bool {
        int r = sq.row + dr, c = sq.col + dc;
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            Piece p = squares_[r][c];
            if (!p.isEmpty()) {
                return p.color == by && (p.type == t1 || p.type == t2);
            }
            r += dr; c += dc;
        }
        return false;
    };

    // Straight
    for (auto& d : std::vector<std::pair<int,int>>{{-1,0},{1,0},{0,-1},{0,1}}) {
        if (checkRay(d.first, d.second, PieceType::Rook, PieceType::Queen)) return true;
    }
    // Diagonal
    for (auto& d : std::vector<std::pair<int,int>>{{-1,-1},{-1,1},{1,-1},{1,1}}) {
        if (checkRay(d.first, d.second, PieceType::Bishop, PieceType::Queen)) return true;
    }

    return false;
}

bool Board::isInCheck(Color c) const {
    Square k = kingSquare(c);
    if (!k.valid()) return false;
    return isSquareAttacked(k, (c == Color::White) ? Color::Black : Color::White);
}

bool Board::canCastleKingside(Color c) const {
    return (c == Color::White) ? whiteKingside_ : blackKingside_;
}

bool Board::canCastleQueenside(Color c) const {
    return (c == Color::White) ? whiteQueenside_ : blackQueenside_;
}

void Board::revokeCastlingRights(Color c) {
    if (c == Color::White) { whiteKingside_ = false; whiteQueenside_ = false; }
    else { blackKingside_ = false; blackQueenside_ = false; }
}

void Board::revokeKingside(Color c) {
    if (c == Color::White) whiteKingside_ = false;
    else blackKingside_ = false;
}

void Board::revokeQueenside(Color c) {
    if (c == Color::White) whiteQueenside_ = false;
    else blackQueenside_ = false;
}

int Board::piecesInHand(Color c, PieceType t) const {
    int type = static_cast<int>(t);
    if (type < static_cast<int>(PieceType::Pawn) || type > static_cast<int>(PieceType::Queen)) return 0;
    int idx = (c == Color::White ? 0 : 5) + (type - 1);
    return pockets_[idx];
}

void Board::setPiecesInHand(Color c, PieceType t, int count) {
    int type = static_cast<int>(t);
    if (type < static_cast<int>(PieceType::Pawn) || type > static_cast<int>(PieceType::Queen)) return;
    int idx = (c == Color::White ? 0 : 5) + (type - 1);
    pockets_[idx] = count;
}

void Board::addToHand(Color c, PieceType t) {
    int type = static_cast<int>(t);
    if (type < static_cast<int>(PieceType::Pawn) || type > static_cast<int>(PieceType::Queen)) return;
    int idx = (c == Color::White ? 0 : 5) + (type - 1);
    ++pockets_[idx];
}

void Board::removeFromHand(Color c, PieceType t) {
    int type = static_cast<int>(t);
    if (type < static_cast<int>(PieceType::Pawn) || type > static_cast<int>(PieceType::Queen)) return;
    int idx = (c == Color::White ? 0 : 5) + (type - 1);
    if (pockets_[idx] > 0) --pockets_[idx];
}

void applyMove(Board& board, const Move& move, Color side) {
    // Crazyhouse drop: place a piece from the pocket onto an empty square.
    if (move.isDrop()) {
        board.removeFromHand(side, move.dropped);
        board.setPiece(move.to, Piece{move.dropped, side});
        board.setEnPassantTarget(Square{-1, -1});
        board.flipSide();
        return;
    }

    Piece moving = board.pieceAt(move.from);
    Piece captured = board.pieceAt(move.to);
    board.makeMove(move);

    // Promotion.
    if (move.promotion != PieceType::None) {
        board.setPiece(move.to, Piece{move.promotion, side});
    }

    // En passant capture.
    if (moving.type == PieceType::Pawn && move.to == board.enPassantTarget()) {
        int epRow = (side == Color::White) ? move.to.row + 1 : move.to.row - 1;
        board.setPiece(Square{epRow, move.to.col}, Piece{});
        if (board.isCrazyhouse()) {
            board.addToHand(side, PieceType::Pawn);
        }
    }

    // Castling rook move.
    if (moving.type == PieceType::King) {
        int row = (side == Color::White) ? 7 : 0;
        if (move.from.row == row && move.from.col == 4) {
            if (move.to.col == 6) {
                board.makeMove(Move{Square{row, 7}, Square{row, 5}});
            } else if (move.to.col == 2) {
                board.makeMove(Move{Square{row, 0}, Square{row, 3}});
            }
        }
    }

    // Castling rights.
    if (moving.type == PieceType::King) {
        board.revokeCastlingRights(side);
    } else {
        if (moving.type == PieceType::Rook) {
            int homeRow = (side == Color::White) ? 7 : 0;
            if (move.from.row == homeRow) {
                if (move.from.col == 0) board.revokeQueenside(side);
                else if (move.from.col == 7) board.revokeKingside(side);
            }
        }
        if (captured.type == PieceType::Rook) {
            int homeRow = (captured.color == Color::White) ? 7 : 0;
            if (move.to.row == homeRow) {
                if (move.to.col == 0) board.revokeQueenside(captured.color);
                else if (move.to.col == 7) board.revokeKingside(captured.color);
            }
        }
    }

    // Crazyhouse: a captured piece changes color and enters the capturer's pocket.
    if (board.isCrazyhouse() && !captured.isEmpty()) {
        board.addToHand(side, captured.type);
    }

    // En passant target.
    if (moving.type == PieceType::Pawn && std::abs(move.to.row - move.from.row) == 2) {
        int epRow = (move.from.row + move.to.row) / 2;
        board.setEnPassantTarget(Square{epRow, move.from.col});
    } else {
        board.setEnPassantTarget(Square{-1, -1});
    }

    board.flipSide();
}

} // namespace Chess
