#pragma once

#include "engine/search.h"

#include <QByteArray>
#include <QProcess>
#include <QString>

namespace mychess::gui {

enum class UciEngineKind { Mite, Stockfish19 };

/// Synchronous UCI client. Construct and use it on the review worker thread.
/// One process is kept alive for the whole review so its hash table can be reused.
class UciChessEngine final {
public:
    UciChessEngine(QString executablePath, UciEngineKind kind);
    ~UciChessEngine();

    UciChessEngine(const UciChessEngine&) = delete;
    UciChessEngine& operator=(const UciChessEngine&) = delete;

    [[nodiscard]] imperion::SearchResult search(const Position& position, int depth);

private:
    QString executablePath_;
    QString engineName_;
    UciEngineKind kind_;
    QProcess process_;
    QByteArray outputBuffer_;
    bool initialized_{false};

    void ensureStarted();
    void sendCommand(const QByteArray& command);
    [[nodiscard]] QString readLine(int timeoutMs);
    [[nodiscard]] mychess::Move parseBestMove(const Position& position,
                                               const QString& uciMove) const;
};

} // namespace mychess::gui
