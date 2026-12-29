#pragma once

#include "core/position.h"

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>

class QPainter;
class QMouseEvent;

namespace mychess::gui {

class ChessBoardWidget final : public QWidget {
public:
    explicit ChessBoardWidget(QWidget* parent = nullptr);

    void resetGame();

    using GameChangedCallback =
        std::function<void(const QStringList& moves, const QString& status,
                           const QString& explanation)>;
    void setGameChangedCallback(GameChangedCallback callback);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    Position position_{Position::startingPosition()};
    Square selectedSquare_{64};
    MoveList selectedMoves_{};
    QStringList moveHistory_{};
    QString latestExplanation_{QStringLiteral(
        "Welcome to MyChess. Select a piece to explore its legal moves.")};
    GameChangedCallback gameChangedCallback_{};

    [[nodiscard]] QRectF boardRect() const noexcept;
    [[nodiscard]] Square squareAt(const QPointF& point) const noexcept;
    [[nodiscard]] QString gameStatus() const;
    void selectSquare(Square square);
    void playSelectedMove(Square destination);
    void notifyGameChanged();
    [[nodiscard]] QString explainMove(const Move& move, char movingPiece,
                                      char capturedPiece, bool givesCheck) const;
    void drawPiece(QPainter& painter, const QRectF& square, char piece) const;
};

} // namespace mychess::gui
