#include "gui/chess_board_widget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QSizePolicy>

#include <algorithm>
#include <utility>

namespace mychess::gui {
namespace {

constexpr qreal BoardMargin = 34.0;

bool isWhitePiece(char piece) noexcept {
    return piece >= 'A' && piece <= 'Z';
}

QString squareName(Square square) {
    const QChar file(static_cast<char>('a' + fileOf(square)));
    const QChar rank(static_cast<char>('1' + rankOf(square)));
    return QString(file) + rank;
}

} // namespace

ChessBoardWidget::ChessBoardWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(520, 520);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
}

void ChessBoardWidget::setGameChangedCallback(GameChangedCallback callback) {
    gameChangedCallback_ = std::move(callback);
    notifyGameChanged();
}

void ChessBoardWidget::resetGame() {
    position_ = Position::startingPosition();
    selectedSquare_ = 64;
    selectedMoves_ = MoveList{};
    moveHistory_.clear();
    update();
    notifyGameChanged();
}

QRectF ChessBoardWidget::boardRect() const noexcept {
    const qreal size = std::max<qreal>(
        0.0, std::min(width() - 2.0 * BoardMargin, height() - 2.0 * BoardMargin));
    return QRectF((width() - size) / 2.0, (height() - size) / 2.0, size, size);
}

Square ChessBoardWidget::squareAt(const QPointF& point) const noexcept {
    const QRectF board = boardRect();
    if (!board.contains(point) || board.width() <= 0.0) {
        return 64;
    }

    const qreal squareSize = board.width() / 8.0;
    const int file = static_cast<int>((point.x() - board.left()) / squareSize);
    const int displayRank = static_cast<int>((point.y() - board.top()) / squareSize);
    if (file < 0 || file >= 8 || displayRank < 0 || displayRank >= 8) {
        return 64;
    }
    return makeSquare(file, 7 - displayRank);
}

QString ChessBoardWidget::gameStatus() const {
    const Color side = position_.sideToMove();
    const bool checked = position_.inCheck(side);
    const MoveList moves = position_.legalMoves();

    if (moves.empty()) {
        if (checked) {
            return side == Color::White
                ? QStringLiteral("Checkmate — Black wins")
                : QStringLiteral("Checkmate — White wins");
        }
        return QStringLiteral("Draw — stalemate");
    }

    QString status = side == Color::White
        ? QStringLiteral("White to move")
        : QStringLiteral("Black to move");
    if (checked) {
        status += QStringLiteral("  •  Check");
    }
    return status;
}

void ChessBoardWidget::selectSquare(Square square) {
    selectedSquare_ = square;
    selectedMoves_ = MoveList{};
    if (square < 64) {
        const char piece = position_.pieceAt(square);
        if (piece != '.' && isWhitePiece(piece) == (position_.sideToMove() == Color::White)) {
            for (const Move move : position_.legalMoves()) {
                if (move.from == square) {
                    selectedMoves_.push(move);
                }
            }
        }
    }
    update();
}

void ChessBoardWidget::playSelectedMove(Square destination) {
    for (const Move move : selectedMoves_) {
        if (move.to == destination) {
            Move chosen = move;
            if (chosen.isPromotion) {
                chosen.promotion = PieceType::Queen;
            }
            const QString notation = squareName(chosen.from) + QStringLiteral("–") +
                                     squareName(chosen.to);
            if (position_.makeMove(chosen)) {
                moveHistory_.append(QStringLiteral("%1. %2")
                    .arg(moveHistory_.size() + 1)
                    .arg(notation));
                selectedSquare_ = 64;
                selectedMoves_ = MoveList{};
                update();
                notifyGameChanged();
                return;
            }
        }
    }
}

void ChessBoardWidget::notifyGameChanged() {
    if (gameChangedCallback_) {
        gameChangedCallback_(moveHistory_, gameStatus());
    }
}

void ChessBoardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    const Square clicked = squareAt(event->position());
    if (clicked >= 64) {
        selectedSquare_ = 64;
        selectedMoves_ = MoveList{};
        update();
        return;
    }

    if (selectedSquare_ < 64) {
        for (const Move move : selectedMoves_) {
            if (move.to == clicked) {
                playSelectedMove(clicked);
                return;
            }
        }
    }

    selectSquare(clicked);
}

void ChessBoardWidget::drawPiece(QPainter& painter, const QRectF& square, char piece) const {
    const bool white = isWhitePiece(piece);
    const char kind = static_cast<char>(white ? piece : piece - 'a' + 'A');
    const QColor fill = white ? QColor(250, 247, 235) : QColor(43, 48, 58);
    const QColor outline = white ? QColor(65, 57, 48) : QColor(238, 230, 211);

    const qreal unit = square.width() / 100.0;
    painter.save();
    painter.translate(square.left() + square.width() * 0.08,
                      square.top() + square.height() * 0.06);
    painter.scale(unit * 0.84, unit * 0.88);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 48));
    painter.drawEllipse(QRectF(17, 84, 68, 10));

    QPainterPath shape;
    switch (kind) {
    case 'P':
        shape.moveTo(28, 82); shape.lineTo(34, 70); shape.lineTo(42, 61);
        shape.lineTo(40, 48); shape.lineTo(34, 43); shape.lineTo(36, 35);
        shape.cubicTo(36, 20, 64, 20, 64, 35);
        shape.lineTo(66, 43); shape.lineTo(60, 48); shape.lineTo(58, 61);
        shape.lineTo(66, 70); shape.lineTo(72, 82); shape.closeSubpath();
        break;
    case 'R':
        shape.moveTo(22, 82); shape.lineTo(28, 70); shape.lineTo(31, 36);
        shape.lineTo(24, 36); shape.lineTo(24, 20); shape.lineTo(37, 20);
        shape.lineTo(37, 29); shape.lineTo(46, 29); shape.lineTo(46, 20);
        shape.lineTo(56, 20); shape.lineTo(56, 29); shape.lineTo(65, 29);
        shape.lineTo(65, 20); shape.lineTo(78, 20); shape.lineTo(78, 36);
        shape.lineTo(71, 36); shape.lineTo(74, 70); shape.lineTo(80, 82);
        shape.closeSubpath();
        break;
    case 'N':
        shape.moveTo(22, 82); shape.lineTo(29, 70); shape.lineTo(35, 56);
        shape.lineTo(31, 42); shape.lineTo(39, 22); shape.lineTo(51, 34);
        shape.lineTo(58, 27); shape.lineTo(76, 43); shape.lineTo(69, 51);
        shape.lineTo(73, 70); shape.lineTo(81, 82); shape.closeSubpath();
        break;
    case 'B':
        shape.moveTo(22, 82); shape.lineTo(29, 70); shape.lineTo(37, 61);
        shape.lineTo(34, 48); shape.cubicTo(24, 34, 39, 18, 50, 18);
        shape.cubicTo(68, 18, 76, 36, 64, 49);
        shape.lineTo(63, 61); shape.lineTo(72, 70); shape.lineTo(79, 82);
        shape.closeSubpath();
        break;
    case 'Q':
        shape.moveTo(18, 82); shape.lineTo(26, 70); shape.lineTo(32, 55);
        shape.lineTo(26, 28); shape.lineTo(42, 42); shape.lineTo(50, 20);
        shape.lineTo(58, 42); shape.lineTo(74, 28); shape.lineTo(68, 55);
        shape.lineTo(74, 70); shape.lineTo(82, 82); shape.closeSubpath();
        break;
    case 'K':
        shape.moveTo(20, 82); shape.lineTo(28, 70); shape.lineTo(35, 58);
        shape.lineTo(35, 43); shape.lineTo(44, 36); shape.lineTo(44, 27);
        shape.lineTo(36, 27); shape.lineTo(36, 20); shape.lineTo(44, 20);
        shape.lineTo(44, 10); shape.lineTo(56, 10); shape.lineTo(56, 20);
        shape.lineTo(64, 20); shape.lineTo(64, 27); shape.lineTo(56, 27);
        shape.lineTo(56, 36); shape.lineTo(65, 43); shape.lineTo(65, 58);
        shape.lineTo(72, 70); shape.lineTo(80, 82); shape.closeSubpath();
        break;
    default:
        painter.restore();
        return;
    }

    painter.setBrush(fill);
    painter.setPen(QPen(outline, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(shape);

    if (kind == 'P') {
        painter.setBrush(fill);
        painter.drawEllipse(QRectF(36, 15, 28, 28));
    } else if (kind == 'N') {
        painter.setBrush(outline);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QRectF(58, 39, 4, 4));
    } else if (kind == 'B') {
        painter.setPen(QPen(outline, 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(44, 27), QPointF(57, 43));
    } else if (kind == 'Q') {
        painter.setPen(Qt::NoPen);
        painter.setBrush(fill);
        painter.drawEllipse(QRectF(20, 19, 11, 11));
        painter.drawEllipse(QRectF(44, 9, 12, 12));
        painter.drawEllipse(QRectF(69, 19, 11, 11));
    } else if (kind == 'K') {
        painter.setPen(QPen(outline, 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(50, 11), QPointF(50, 31));
        painter.drawLine(QPointF(41, 20), QPointF(59, 20));
    }

    painter.setBrush(fill);
    painter.setPen(QPen(outline, 2.4));
    painter.drawRoundedRect(QRectF(17, 78, 66, 8), 3, 3);
    painter.restore();
}

void ChessBoardWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(28, 31, 38));

    const QRectF board = boardRect();
    const qreal cell = board.width() / 8.0;
    const QColor light(232, 218, 190);
    const QColor dark(119, 146, 111);
    const QColor selected(246, 220, 95, 190);
    const QColor moveDot(36, 45, 49, 115);

    for (int displayRank = 0; displayRank < 8; ++displayRank) {
        for (int file = 0; file < 8; ++file) {
            const int rank = 7 - displayRank;
            const Square square = makeSquare(file, rank);
            const QRectF cellRect(board.left() + file * cell,
                                  board.top() + displayRank * cell, cell, cell);
            painter.fillRect(cellRect, ((file + rank) % 2 == 0) ? dark : light);

            if (square == selectedSquare_) {
                painter.fillRect(cellRect, selected);
                painter.setPen(QPen(QColor(255, 239, 150), 3));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(cellRect.adjusted(1.5, 1.5, -1.5, -1.5));
            }

            const char piece = position_.pieceAt(square);
            if (piece != '.') {
                drawPiece(painter, cellRect.adjusted(cell * 0.06, cell * 0.04,
                                                     -cell * 0.06, -cell * 0.04), piece);
            }
        }
    }

    for (const Move move : selectedMoves_) {
        const int file = fileOf(move.to);
        const int displayRank = 7 - rankOf(move.to);
        const QRectF target(board.left() + file * cell,
                            board.top() + displayRank * cell, cell, cell);
        if (position_.pieceAt(move.to) == '.') {
            painter.setPen(Qt::NoPen);
            painter.setBrush(moveDot);
            painter.drawEllipse(target.center(), cell * 0.14, cell * 0.14);
        } else {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(moveDot, std::max<qreal>(3.0, cell * 0.07)));
            painter.drawEllipse(target.adjusted(cell * 0.08, cell * 0.08,
                                                 -cell * 0.08, -cell * 0.08));
        }
    }

    QFont labels = painter.font();
    labels.setPointSize(9);
    labels.setBold(true);
    painter.setFont(labels);
    for (int file = 0; file < 8; ++file) {
        const QString label(QChar(static_cast<char>('a' + file)));
        painter.setPen((file % 2 == 0) ? light : dark);
        painter.drawText(QRectF(board.left() + file * cell, board.bottom() + 5,
                                cell, 18), Qt::AlignHCenter | Qt::AlignTop, label);
    }
    for (int rank = 0; rank < 8; ++rank) {
        const QString label(QString::number(8 - rank));
        painter.setPen((rank % 2 == 0) ? dark : light);
        painter.drawText(QRectF(board.left() - 22, board.top() + rank * cell,
                                16, cell), Qt::AlignVCenter | Qt::AlignRight, label);
    }
}

} // namespace mychess::gui
