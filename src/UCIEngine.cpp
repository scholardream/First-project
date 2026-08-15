#include "UCIEngine.hpp"
#include <sstream>
#include <vector>
#include <cctype>

#ifdef _WIN32
#else
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#endif

namespace Chess {

UCIEngine::UCIEngine(const std::string& enginePath) : enginePath_(enginePath) {
    available_ = start();
}

UCIEngine::~UCIEngine() {
    stop();
}

#ifdef _WIN32

bool UCIEngine::start() {
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE inRead = nullptr, inWrite = nullptr;
    HANDLE outRead = nullptr, outWrite = nullptr;
    if (!CreatePipe(&inRead, &inWrite, &sa, 0)) return false;
    if (!CreatePipe(&outRead, &outWrite, &sa, 0)) {
        CloseHandle(inRead);
        CloseHandle(inWrite);
        return false;
    }
    // The parent keeps inWrite and outRead; the engine inherits inRead and outWrite.
    SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);

    std::string cmdLine = "\"" + enginePath_ + "\"";
    std::vector<char> cmdBuf(cmdLine.begin(), cmdLine.end());
    cmdBuf.push_back('\0');

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = inRead;
    si.hStdOutput = outWrite;
    si.hStdError = outWrite;

    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(nullptr, cmdBuf.data(), nullptr, nullptr, TRUE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        CloseHandle(inRead);
        CloseHandle(inWrite);
        CloseHandle(outRead);
        CloseHandle(outWrite);
        return false;
    }

    CloseHandle(pi.hThread);
    CloseHandle(inRead);     // parent's copy of the engine's stdin
    CloseHandle(outWrite);   // parent's copy of the engine's stdout

    childInWrite_ = inWrite;
    childOutRead_ = outRead;
    processHandle_ = pi.hProcess;
    started_ = true;

    if (!writeLine("uci")) { stop(); return false; }
    if (!waitForToken("uciok")) { stop(); return false; }
    if (!writeLine("isready")) { stop(); return false; }
    if (!waitForToken("readyok")) { stop(); return false; }
    return true;
}

bool UCIEngine::writeLine(const std::string& line) {
    std::string data = line + "\n";
    DWORD written = 0;
    if (!WriteFile(childInWrite_, data.data(), static_cast<DWORD>(data.size()), &written, nullptr)) {
        return false;
    }
    return written == static_cast<DWORD>(data.size());
}

bool UCIEngine::readLine(std::string& line) {
    line.clear();
    char ch;
    DWORD read = 0;
    while (true) {
        if (!ReadFile(childOutRead_, &ch, 1, &read, nullptr) || read == 0) {
            return !line.empty();
        }
        if (ch == '\n') {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return true;
        }
        line += ch;
    }
}

void UCIEngine::stop() {
    if (started_) {
        writeLine("quit");
    }
    if (childInWrite_) { CloseHandle(childInWrite_); childInWrite_ = nullptr; }
    if (childOutRead_) { CloseHandle(childOutRead_); childOutRead_ = nullptr; }
    if (processHandle_) {
        if (WaitForSingleObject(processHandle_, 300) == WAIT_TIMEOUT) {
            TerminateProcess(processHandle_, 0);
        }
        CloseHandle(processHandle_);
        processHandle_ = nullptr;
    }
    started_ = false;
}

#else // POSIX

bool UCIEngine::start() {
    int inPipe[2], outPipe[2];
    if (pipe(inPipe) != 0) return false;
    if (pipe(outPipe) != 0) {
        close(inPipe[0]);
        close(inPipe[1]);
        return false;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(inPipe[0]); close(inPipe[1]);
        close(outPipe[0]); close(outPipe[1]);
        return false;
    }

    if (pid == 0) {
        // Child: wire the pipes to stdin/stdout/stderr and exec the engine.
        dup2(inPipe[0], STDIN_FILENO);
        dup2(outPipe[1], STDOUT_FILENO);
        dup2(outPipe[1], STDERR_FILENO);
        close(inPipe[0]); close(inPipe[1]);
        close(outPipe[0]); close(outPipe[1]);
        execlp(enginePath_.c_str(), enginePath_.c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }

    // Parent.
    close(inPipe[0]);
    close(outPipe[1]);
    pid_ = pid;
    childIn_ = inPipe[1];
    childOut_ = outPipe[0];
    started_ = true;

    if (!writeLine("uci")) { stop(); return false; }
    if (!waitForToken("uciok")) { stop(); return false; }
    if (!writeLine("isready")) { stop(); return false; }
    if (!waitForToken("readyok")) { stop(); return false; }
    return true;
}

bool UCIEngine::writeLine(const std::string& line) {
    std::string data = line + "\n";
    ssize_t n = write(childIn_, data.data(), data.size());
    return n == static_cast<ssize_t>(data.size());
}

bool UCIEngine::readLine(std::string& line) {
    line.clear();
    char ch;
    while (true) {
        ssize_t n = read(childOut_, &ch, 1);
        if (n <= 0) return !line.empty();
        if (ch == '\n') {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return true;
        }
        line += ch;
    }
}

void UCIEngine::stop() {
    if (started_) {
        writeLine("quit");
    }
    if (childIn_ >= 0) { close(childIn_); childIn_ = -1; }
    if (childOut_ >= 0) { close(childOut_); childOut_ = -1; }
    if (pid_ > 0) {
        int status = 0;
        for (int i = 0; i < 30; ++i) {
            pid_t r = waitpid(pid_, &status, WNOHANG);
            if (r == pid_ || r < 0) break;
            usleep(10000);
        }
        if (kill(pid_, 0) == 0) kill(pid_, SIGKILL);
        waitpid(pid_, &status, 0);
        pid_ = -1;
    }
    started_ = false;
}

#endif // _WIN32

bool UCIEngine::waitForToken(const std::string& token, int maxLines) {
    std::string line;
    for (int i = 0; i < maxLines; ++i) {
        if (!readLine(line)) return false;
        if (line.find(token) != std::string::npos) return true;
    }
    return false;
}

bool UCIEngine::findBestMove(const Board& board, int depth, Move& outMove) {
    if (!available_ || !started_) return false;

    if (!writeLine("position fen " + board.toFEN())) return false;
    if (!writeLine("go depth " + std::to_string(depth))) return false;

    std::string bestUci;
    std::string line;
    while (readLine(line)) {
        if (line.rfind("bestmove", 0) == 0) {
            std::istringstream iss(line);
            std::string token;
            iss >> token;          // "bestmove"
            if (iss >> token) bestUci = token;
            break;
        }
    }

    if (bestUci.size() < 4) return false;

    Square from = Square::fromNotation(bestUci.substr(0, 2));
    Square to = Square::fromNotation(bestUci.substr(2, 2));
    if (!from.valid() || !to.valid()) return false;

    // Handle promotion (e.g. "e7e8q").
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

} // namespace Chess
