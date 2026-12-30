#pragma once

#include "engine/search.h"

#include <QByteArray>
#include <QProcess>
#include <QString>

namespace mychess::gui {

/// Synchronous UCI client. Construct and use it on the worker thread that
/// performs Game Review; its process and transposition table are reused.
class StockfishUciEngine final {
public:
    explicit StockfishUciEngine(QString executablePath);
    ~StockfishUciEngine();

    StockfishUciEngine(const StockfishUciEngine&) = delete;
    StockfishUciEngine& operator=(const StockfishUciEngine&) = delete;

    [[nodiscard]] imperion::SearchResult search(const Position& position, int depth);

private:
    QString executablePath_;
    QString engineName_;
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
