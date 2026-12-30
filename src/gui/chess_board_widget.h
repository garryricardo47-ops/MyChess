#pragma once

#include "core/position.h"

#include <QColor>
#include <QPointF>
#include <QPixmap>
#include <QHash>
#include <QVector>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <cstdint>
#include <vector>

class QPainter;
class QMouseEvent;
class QThread;

namespace mychess::gui {

class ChessBoardWidget final : public QWidget {
public:
    explicit ChessBoardWidget(QWidget* parent = nullptr);
    ~ChessBoardWidget() override;

    void resetGame();
    void setEngineOpponentEnabled(bool enabled);
    [[nodiscard]] std::vector<Position> positionHistory() const;
    [[nodiscard]] std::vector<Move> playedMoves() const;

    using GameChangedCallback =
        std::function<void(const QStringList& moves, const QString& status,
                           const QString& explanation)>;
    void setGameChangedCallback(GameChangedCallback callback);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    struct BoardArrow { Square from{64}; Square to{64}; QColor color{}; };
    QVector<BoardArrow> arrows_{};
    Square arrowStart_{64};
    Square arrowPreview_{64};
    QColor arrowColor_{QStringLiteral("#28a745")};
    bool drawingArrow_{false};
    Square dragStart_{64};
    QPointF dragPosition_{};
    bool draggingPiece_{false};
    bool dragMoved_{false};

    Position position_{Position::startingPosition()};
    std::vector<Position> positionHistory_{Position::startingPosition()};
    std::vector<Move> playedMoves_{};
    Square selectedSquare_{64};
    MoveList selectedMoves_{};
    QStringList moveHistory_{};
    QString latestExplanation_{QStringLiteral(
        "Welcome to MyChess. Select a piece to explore its legal moves.")};
    GameChangedCallback gameChangedCallback_{};
    QHash<char, QPixmap> neoPieces_{};
    bool engineOpponentEnabled_{false};
    bool engineThinking_{false};
    std::uint64_t positionRevision_{0};
    std::uint64_t engineRequestId_{0};

    [[nodiscard]] QRectF boardRect() const noexcept;
    [[nodiscard]] Square squareAt(const QPointF& point) const noexcept;
    [[nodiscard]] QString gameStatus() const;
    void selectSquare(Square square);
    void playSelectedMove(Square destination);
    void applyMove(const Move& move);
    void startEngineMove();
    void notifyGameChanged();
    [[nodiscard]] QString explainMove(const Move& move, char movingPiece,
                                      char capturedPiece, bool givesCheck) const;
    void drawPiece(QPainter& painter, const QRectF& square, char piece) const;
    void drawArrow(QPainter& painter, Square from, Square to, const QColor& color,
                   bool preview = false) const;
};

} // namespace mychess::gui
