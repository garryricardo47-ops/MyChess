#include "gui/uci_chess_engine.h"

#include <QElapsedTimer>
#include <QIODevice>
#include <QStringList>

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace mychess::gui {
namespace {

constexpr int StartupTimeoutMs = 15'000;
constexpr int SearchTimeoutMs = 180'000;
constexpr int HashMegabytes = 128;
constexpr int MateScore = 30'000;

int boundedInteger(const std::string& value, int fallback = 0) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(value, &consumed);
        return consumed == value.size() ? parsed : fallback;
    } catch (...) {
        return fallback;
    }
}

mychess::PieceType promotionType(char value) {
    switch (value) {
    case 'n': return mychess::PieceType::Knight;
    case 'b': return mychess::PieceType::Bishop;
    case 'r': return mychess::PieceType::Rook;
    case 'q': return mychess::PieceType::Queen;
    default: throw std::runtime_error("The analysis engine returned an invalid promotion move.");
    }
}

} // namespace

UciChessEngine::UciChessEngine(QString executablePath, UciEngineKind kind)
    : executablePath_(std::move(executablePath)), kind_(kind) {
}

UciChessEngine::~UciChessEngine() {
    if (process_.state() == QProcess::Running) {
        process_.write("quit\n");
        if (!process_.waitForFinished(2'000)) {
            process_.terminate();
            if (!process_.waitForFinished(1'000)) process_.kill();
        }
    }
}

void UciChessEngine::sendCommand(const QByteArray& command) {
    if (process_.state() != QProcess::Running) {
        throw std::runtime_error("Analysis engine process is not running.");
    }
    const QByteArray line = command + '\n';
    if (process_.write(line) != line.size() || !process_.waitForBytesWritten(5'000)) {
        throw std::runtime_error(
            QStringLiteral("Could not send a command to Stockfish: %1")
                .arg(process_.errorString()).toStdString());
    }
}

QString UciChessEngine::readLine(int timeoutMs) {
    QElapsedTimer timer;
    timer.start();
    while (true) {
        const qsizetype newline = outputBuffer_.indexOf('\n');
        if (newline >= 0) {
            QByteArray line = outputBuffer_.left(newline);
            outputBuffer_.remove(0, newline + 1);
            if (line.endsWith('\r')) line.chop(1);
            return QString::fromUtf8(line);
        }

        outputBuffer_ += process_.readAllStandardOutput();
        if (outputBuffer_.contains('\n')) continue;

        const int remaining = timeoutMs - static_cast<int>(timer.elapsed());
        if (remaining <= 0) {
            throw std::runtime_error("Timed out waiting for a response from the analysis engine.");
        }
        const bool ready = process_.waitForReadyRead(std::min(remaining, 1'000));
        outputBuffer_ += process_.readAllStandardOutput();
        if (!ready && process_.state() != QProcess::Running) {
            const QString details = QString::fromLocal8Bit(process_.readAllStandardError());
            throw std::runtime_error(
                QStringLiteral("Analysis engine stopped unexpectedly. %1 %2")
                    .arg(process_.errorString(), details).toStdString());
        }
    }
}

void UciChessEngine::ensureStarted() {
    if (initialized_) return;

    process_.setProgram(executablePath_);
    process_.setProcessChannelMode(QProcess::SeparateChannels);
    process_.start(QIODevice::ReadWrite);
    if (!process_.waitForStarted(StartupTimeoutMs)) {
        throw std::runtime_error(
            QStringLiteral("Could not start the analysis engine at '%1': %2")
                .arg(executablePath_, process_.errorString()).toStdString());
    }

    sendCommand("uci");
    QElapsedTimer handshake;
    handshake.start();
    while (true) {
        const QString line = readLine(StartupTimeoutMs);
        if (line.startsWith(QStringLiteral("id name "))) engineName_ = line.mid(8).trimmed();
        if (line == QStringLiteral("uciok")) break;
        if (handshake.elapsed() > StartupTimeoutMs) {
            throw std::runtime_error("The analysis engine did not complete its UCI handshake.");
        }
    }
    const QString expectedName = kind_ == UciEngineKind::Mite
        ? QStringLiteral("Mite") : QStringLiteral("Stockfish 19");
    if (!engineName_.startsWith(expectedName)) {
        throw std::runtime_error(
            QStringLiteral("Expected %1, but the selected executable identifies itself as '%2'.")
                .arg(expectedName,
                     engineName_.isEmpty() ? QStringLiteral("unknown engine") : engineName_)
                .toStdString());
    }

    // Mite has a fixed 16 MB hash table and does not implement UCI setoption.
    // Stockfish supports both options, so tune it within reasonable desktop limits.
    if (kind_ == UciEngineKind::Stockfish19) {
        const unsigned int cores = std::thread::hardware_concurrency();
        const int threads = std::clamp(static_cast<int>(cores == 0 ? 2U : cores), 1, 4);
        sendCommand(QStringLiteral("setoption name Threads value %1").arg(threads).toUtf8());
        sendCommand(QStringLiteral("setoption name Hash value %1").arg(HashMegabytes).toUtf8());
    }
    sendCommand("isready");

    QElapsedTimer readyTimer;
    readyTimer.start();
    while (true) {
        if (readLine(StartupTimeoutMs) == QStringLiteral("readyok")) break;
        if (readyTimer.elapsed() > StartupTimeoutMs) {
            throw std::runtime_error("Stockfish did not become ready.");
        }
    }
    initialized_ = true;
}

mychess::Move UciChessEngine::parseBestMove(
    const Position& position, const QString& uciMove) const {
    if (uciMove.size() < 4 || uciMove == QStringLiteral("(none)") ||
        uciMove == QStringLiteral("0000")) {
        throw std::runtime_error("Stockfish did not return a legal move.");
    }
    const auto file = [](QChar value) {
        const ushort code = value.toLower().unicode();
        return (code >= 'a' && code <= 'h') ? static_cast<int>(code - 'a') : -1;
    };
    const auto rank = [](QChar value) {
        const ushort code = value.unicode();
        return (code >= '1' && code <= '8') ? static_cast<int>(code - '1') : -1;
    };

    const int fromFile = file(uciMove.at(0));
    const int fromRank = rank(uciMove.at(1));
    const int toFile = file(uciMove.at(2));
    const int toRank = rank(uciMove.at(3));
    if (fromFile < 0 || fromRank < 0 || toFile < 0 || toRank < 0) {
        throw std::runtime_error("The analysis engine returned malformed UCI move coordinates.");
    }

    const Square from = makeSquare(fromFile, fromRank);
    const Square to = makeSquare(toFile, toRank);
    const bool promotion = uciMove.size() >= 5;
    const mychess::PieceType promotedPiece = promotion
        ? promotionType(uciMove.at(4).toLatin1()) : mychess::PieceType::Queen;
    for (const Move move : position.legalMoves()) {
        if (move.from != from || move.to != to || move.isPromotion != promotion) continue;
        if (promotion && move.promotion != promotedPiece) continue;
        return move;
    }

    throw std::runtime_error(
        QStringLiteral("The analysis engine returned a move that is not legal in the supplied position: %1")
            .arg(uciMove).toStdString());
}

imperion::SearchResult UciChessEngine::search(const Position& position, int depth) {
    if (depth < 1 || depth > 24) {
        throw std::invalid_argument("Analysis depth must be between 1 and 24.");
    }
    ensureStarted();
    sendCommand(QStringLiteral("position fen %1")
                    .arg(QString::fromStdString(position.toFen())).toUtf8());
    sendCommand(QStringLiteral("go depth %1").arg(depth).toUtf8());

    imperion::SearchResult result;
    QString bestMoveText;
    QElapsedTimer searchTimer;
    searchTimer.start();

    while (true) {
        const QString line = readLine(SearchTimeoutMs);
        if (line.startsWith(QStringLiteral("info "))) {
            std::istringstream input(line.toStdString());
            std::vector<std::string> tokens;
            std::string token;
            while (input >> token) tokens.push_back(token);
            for (std::size_t index = 1; index + 1 < tokens.size(); ++index) {
                if (tokens[index] == "depth") {
                    result.completedDepth = std::max(
                        result.completedDepth, boundedInteger(tokens[index + 1]));
                } else if (tokens[index] == "nodes") {
                    try {
                        result.nodes = std::stoull(tokens[index + 1]);
                    } catch (...) {
                        // Ignore malformed optional telemetry.
                    }
                } else if (tokens[index] == "score" && index + 2 < tokens.size()) {
                    if (tokens[index + 1] == "cp") {
                        result.scoreCp = boundedInteger(tokens[index + 2]);
                    } else if (tokens[index + 1] == "mate") {
                        const int mate = boundedInteger(tokens[index + 2]);
                        const int distance = std::clamp(std::abs(mate), 0, 1'000);
                        result.scoreCp = mate > 0 ? MateScore - distance : -MateScore + distance;
                    }
                }
            }
        } else if (line.startsWith(QStringLiteral("bestmove "))) {
            const QStringList fields = line.split(' ', Qt::SkipEmptyParts);
            if (fields.size() >= 2) bestMoveText = fields.at(1);
            break;
        }
        if (searchTimer.elapsed() > SearchTimeoutMs) {
            throw std::runtime_error("The analysis engine exceeded the three-minute search safety timeout.");
        }
    }

    if (bestMoveText.isEmpty() || bestMoveText == QStringLiteral("(none)") ||
        bestMoveText == QStringLiteral("0000")) return result;

    result.bestMove = parseBestMove(position, bestMoveText);
    result.hasMove = true;
    return result;
}

} // namespace mychess::gui
