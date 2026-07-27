#include "UCIEngine.hpp"
#include "MoveValidator.hpp"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <random>
#include <algorithm>

namespace Chess {

UCIEngine::UCIEngine(const std::string& enginePath) : enginePath_(enginePath) {
    // Try to detect if engine exists by running a trivial command
    std::string cmd = enginePath_ + " > nul 2>&1";
    int ret = std::system(cmd.c_str());
    // stockfish exits immediately without input, so any non-error code means it exists
    available_ = (ret == 0);
}

bool UCIEngine::findBestMove(const Board& board, int depth, Move& outMove) {
    if (!available_) return false;

    std::string fen = board.toFEN();
    std::ostringstream cmdStream;
    cmdStream << "uci\n"
              << "isready\n"
              << "position fen " << fen << "\n"
              << "go depth " << depth << "\n";
    std::string commands = cmdStream.str();

    std::string output;
    if (!executeEngine(commands, output)) return false;

    // Parse bestmove from output, e.g. "bestmove e2e4 ponder e7e5"
    std::istringstream iss(output);
    std::string line;
    std::string bestUci;
    while (std::getline(iss, line)) {
        if (line.find("bestmove") != std::string::npos) {
            std::istringstream lineStream(line);
            std::string token;
            lineStream >> token;       // "bestmove"
            if (lineStream >> token) {
                bestUci = token;       // "e2e4"
            }
            break;
        }
    }

    if (bestUci.size() < 4) return false;

    Square from = Square::fromNotation(bestUci.substr(0, 2));
    Square to = Square::fromNotation(bestUci.substr(2, 2));
    if (!from.valid() || !to.valid()) return false;

    // Handle promotion (e.g., e7e8q)
    PieceType promo = PieceType::None;
    if (bestUci.size() >= 5) {
        char pc = static_cast<char>(std::tolower(static_cast<unsigned char>(bestUci[4])));
        switch (pc) {
            case 'q': promo = PieceType::Queen; break;
            case 'r': promo = PieceType::Rook; break;
            case 'b': promo = PieceType::Bishop; break;
            case 'n': promo = PieceType::Knight; break;
            default: break;
        }
    }

    outMove = Move{from, to, promo};
    return true;
}

Move UCIEngine::randomLegalMove(const Board& board, Color side) {
    auto moves = MoveValidator::generateLegalMoves(board, side);
    if (moves.empty()) return Move{};
    static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
    std::uniform_int_distribution<size_t> dist(0, moves.size() - 1);
    return moves[dist(rng)];
}

bool UCIEngine::executeEngine(const std::string& commands, std::string& output) {
    // Write commands to temp file
    const char* cmdFile = "_stockfish_in.txt";
    const char* outFile = "_stockfish_out.txt";

    {
        std::ofstream ofs(cmdFile);
        if (!ofs) return false;
        ofs << commands;
    }

    // Run engine with input/output redirection
    std::ostringstream systemCmd;
#ifdef _WIN32
    systemCmd << "cmd /C \"" << enginePath_ << "\" < " << cmdFile << " > " << outFile << " 2>&1";
#else
    systemCmd << enginePath_ << " < " << cmdFile << " > " << outFile << " 2>&1";
#endif

    int ret = std::system(systemCmd.str().c_str());
    if (ret != 0) return false;

    // Read output
    {
        std::ifstream ifs(outFile);
        if (!ifs) return false;
        std::ostringstream oss;
        oss << ifs.rdbuf();
        output = oss.str();
    }

    // Clean up temp files (best effort)
    std::remove(cmdFile);
    std::remove(outFile);

    return true;
}

} // namespace Chess
