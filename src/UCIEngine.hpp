#pragma once

#include "Engine.hpp"
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/types.h>
#endif

namespace Chess {

// A persistent UCI engine (e.g. Stockfish). The process is spawned once and kept
// alive; each findBestMove() sends "position ... / go ..." over the engine's
// stdin and blocks until the engine replies with a "bestmove ..." line.
class UCIEngine : public Engine {
public:
    explicit UCIEngine(const std::string& enginePath = "stockfish");
    ~UCIEngine() override;

    bool isAvailable() const override { return available_; }
    bool findBestMove(const Board& board, int depth, Move& outMove) override;

private:
    bool start();
    void stop();
    bool writeLine(const std::string& line);
    bool readLine(std::string& line);
    bool waitForToken(const std::string& token, int maxLines = 2000);

    std::string enginePath_;
    bool available_ = false;
    bool started_ = false;

#ifdef _WIN32
    HANDLE childInWrite_ = nullptr;   // parent -> engine stdin
    HANDLE childOutRead_ = nullptr;   // engine stdout -> parent
    HANDLE processHandle_ = nullptr;
#else
    pid_t pid_ = -1;
    int childIn_ = -1;    // fd the parent writes to
    int childOut_ = -1;   // fd the parent reads from
#endif
};

} // namespace Chess
