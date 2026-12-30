#include "gui/chess_board_widget.h"

#include "engine/search.h"

#include <QLinearGradient>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QMetaObject>
#include <QThread>
#include <QTimer>
#include <QCoreApplication>
#include <QApplication>
#include <QDir>
#include <QPainterPath>
#include <QPolygonF>
#include <QPen>
#include <QSizePolicy>

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace mychess::gui {
namespace {

constexpr qreal BoardMargin = 34.0;

bool isWhitePiece(char piece) noexcept {
    return piece >= 'A' && piece <= 'Z';
}

QString squareName(Square square) {
    return QString(QChar(static_cast<char>('a' + fileOf(square)))) +
           QString::number(rankOf(square) + 1);
}

QString pieceName(char piece) {
    switch (static_cast<char>(piece >= 'a' && piece <= 'z' ? piece - 'a' + 'A' : piece)) {
    case 'P': return QStringLiteral("pawn");
    case 'N': return QStringLiteral("knight");
    case 'B': return QStringLiteral("bishop");
    case 'R': return QStringLiteral("rook");
    case 'Q': return QStringLiteral("queen");
    case 'K': return QStringLiteral("king");
    default: return QStringLiteral("piece");
    }
}

} // namespace

ChessBoardWidget::ChessBoardWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(520, 520);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    const QString assetDir = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("assets/pieces/neo"));
    const QList<QPair<char, QString>> pieceFiles = {
        {'K', QStringLiteral("wk.png")}, {'Q', QStringLiteral("wq.png")},
        {'R', QStringLiteral("wr.png")}, {'B', QStringLiteral("wb.png")},
        {'N', QStringLiteral("wn.png")}, {'P', QStringLiteral("wp.png")},
        {'k', QStringLiteral("bk.png")}, {'q', QStringLiteral("bq.png")},
        {'r', QStringLiteral("br.png")}, {'b', QStringLiteral("bb.png")},
        {'n', QStringLiteral("bn.png")}, {'p', QStringLiteral("bp.png")}
    };
    for (const auto& [piece, filename] : pieceFiles) {
        QPixmap image(QDir(assetDir).filePath(filename));
        if (!image.isNull()) neoPieces_.insert(piece, image);
    }
}
ChessBoardWidget::~ChessBoardWidget() {
    const auto threads = findChildren<QThread*>(QString(), Qt::FindDirectChildrenOnly);
    for (QThread* thread : threads) {
        if (thread->isRunning()) thread->wait();
    }
}

void ChessBoardWidget::setEngineOpponentEnabled(bool enabled) {
    if (engineOpponentEnabled_ == enabled) return;
    engineOpponentEnabled_ = enabled;
    ++engineRequestId_;
    engineThinking_ = false;
    latestExplanation_ = enabled
        ? QStringLiteral("You are White. IMPERION will play Black after your move.")
        : QStringLiteral("Engine opponent disabled. You can play both sides.");
    notifyGameChanged();
    if (enabled && position_.sideToMove() == Color::Black) startEngineMove();
}

void ChessBoardWidget::setGameChangedCallback(GameChangedCallback callback) {
    gameChangedCallback_ = std::move(callback);
    notifyGameChanged();
}

std::vector<Position> ChessBoardWidget::positionHistory() const {
    return positionHistory_;
}

std::vector<Move> ChessBoardWidget::playedMoves() const {
    return playedMoves_;
}

void ChessBoardWidget::resetGame() {
    ++positionRevision_;
    ++engineRequestId_;
    engineThinking_ = false;
    position_ = Position::startingPosition();
    positionHistory_.clear();
    positionHistory_.push_back(position_);
    playedMoves_.clear();
    selectedSquare_ = 64;
    selectedMoves_ = MoveList{};
    arrows_.clear();
    drawingArrow_ = false;
    moveHistory_.clear();
    latestExplanation_ = QStringLiteral(
        "New game started. Develop your pieces, control the center, and keep your king safe.");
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

    if (engineThinking_) return QStringLiteral("IMPERION is thinking...");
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
            if (!selectedMoves_.empty()) {
                latestExplanation_ = QStringLiteral(
                    "This %1 has %2 legal destination(s). The highlighted squares show where it can move.")
                    .arg(pieceName(piece))
                    .arg(selectedMoves_.size());
                notifyGameChanged();
            }
        }
    }
    update();
}

QString ChessBoardWidget::explainMove(const Move& move, char movingPiece,
                                      char capturedPiece, bool givesCheck) const {
    const QString name = pieceName(movingPiece);
    const QString from = squareName(move.from);
    const QString to = squareName(move.to);
    QString explanation;

    if ((movingPiece == 'K' || movingPiece == 'k') &&
        std::abs(static_cast<int>(fileOf(move.to)) - static_cast<int>(fileOf(move.from))) == 2) {
        explanation = QStringLiteral(
            "Castling moves the king toward safety and brings the rook into the game.");
    } else if (move.isPromotion) {
        explanation = QStringLiteral(
            "Promotion: the pawn reaches the last rank and becomes a queen, gaining major attacking power.");
    } else if (capturedPiece != '.') {
        explanation = QStringLiteral(
            "The %1 captures the %2 on %3. You win material and remove an opposing piece.")
            .arg(name, pieceName(capturedPiece), to);
    } else if (movingPiece == 'P' || movingPiece == 'p') {
        explanation = QStringLiteral(
            "The pawn advances from %1 to %2, influencing nearby squares and helping claim space.")
            .arg(from, to);
    } else if (movingPiece == 'N' || movingPiece == 'n') {
        explanation = QStringLiteral(
            "The knight develops from %1 to %2. Knights are especially effective near the center, where they control more squares.")
            .arg(from, to);
    } else if (movingPiece == 'B' || movingPiece == 'b') {
        explanation = QStringLiteral(
            "The bishop moves from %1 to %2, opening or improving a diagonal and increasing long-range influence.")
            .arg(from, to);
    } else if (movingPiece == 'R' || movingPiece == 'r') {
        explanation = QStringLiteral(
            "The rook moves from %1 to %2, improving its control of the rank or file.")
            .arg(from, to);
    } else if (movingPiece == 'Q' || movingPiece == 'q') {
        explanation = QStringLiteral(
            "The queen moves from %1 to %2, combining rook-like and bishop-like movement. Keep her protected.")
            .arg(from, to);
    } else {
        explanation = QStringLiteral(
            "The king moves from %1 to %2. King safety is the priority throughout the game.")
            .arg(from, to);
    }

    if (givesCheck) {
        explanation += QStringLiteral(" Check! The opposing king is under attack.");
    }
    return explanation;
}

void ChessBoardWidget::playSelectedMove(Square destination) {
    for (const Move move : selectedMoves_) {
        if (move.to == destination) {
            Move chosen = move;
            if (chosen.isPromotion) chosen.promotion = PieceType::Queen;
            applyMove(chosen);
            return;
        }
    }
}

void ChessBoardWidget::applyMove(const Move& move) {
    const char movingPiece = position_.pieceAt(move.from);
    char capturedPiece = position_.pieceAt(move.to);
    if (capturedPiece == '.' && (movingPiece == 'P' || movingPiece == 'p')
        && move.to == position_.enPassantSquare()) {
        capturedPiece = position_.sideToMove() == Color::White ? 'p' : 'P';
    }

    if (!position_.makeMove(move)) return;
    playedMoves_.push_back(move);
    positionHistory_.push_back(position_);
    ++positionRevision_;

    const bool givesCheck = position_.inCheck(position_.sideToMove());
    const QString notation = squareName(move.from) + QStringLiteral("–") +
                             squareName(move.to);
    const int moveNumber = (moveHistory_.size() / 2) + 1;
    const QString prefix = (moveHistory_.size() % 2 == 0)
        ? QStringLiteral("%1. ").arg(moveNumber)
        : QStringLiteral("%1... ").arg(moveNumber);
    QString moveText = prefix + notation;
    if (move.isPromotion) moveText += QStringLiteral("=Q");
    moveHistory_.append(moveText);
    latestExplanation_ = explainMove(move, movingPiece, capturedPiece, givesCheck);
    selectedSquare_ = 64;
    selectedMoves_ = MoveList{};
    update();
    notifyGameChanged();

    if (engineOpponentEnabled_ && position_.sideToMove() == Color::Black)
        QTimer::singleShot(0, this, [this] { startEngineMove(); });
}

void ChessBoardWidget::startEngineMove() {
    if (!engineOpponentEnabled_ || engineThinking_ || position_.sideToMove() != Color::Black)
        return;

    engineThinking_ = true;
    const std::uint64_t requestId = ++engineRequestId_;
    const std::uint64_t revision = positionRevision_;
    const Position snapshot = position_;
    latestExplanation_ = QStringLiteral("IMPERION is searching for its move...");
    update();
    notifyGameChanged();

    QThread* worker = QThread::create([this, snapshot, requestId, revision] {
        imperion::Search search;
        const imperion::SearchResult result = search.findBestMove(snapshot, 4);
        QMetaObject::invokeMethod(this, [this, result, requestId, revision] {
            if (requestId != engineRequestId_ || revision != positionRevision_) return;
            engineThinking_ = false;

            if (!engineOpponentEnabled_) return;
            if (!result.hasMove) {
                latestExplanation_ = QStringLiteral("IMPERION has no legal move.");
                notifyGameChanged();
                return;
            }

            bool foundLegalMove = false;
            for (const Move legal : position_.legalMoves()) {
                if (legal == result.bestMove) {
                    foundLegalMove = true;
                    break;
                }
            }
            if (foundLegalMove) {
                latestExplanation_ = QStringLiteral(
                    "IMPERION chooses this move after searching depth %1 (%2 nodes).")
                    .arg(result.completedDepth).arg(result.nodes);
                applyMove(result.bestMove);
            } else {
                latestExplanation_ = QStringLiteral(
                    "IMPERION returned a move that failed legal-move validation.");
                notifyGameChanged();
            }
        }, Qt::QueuedConnection);
    });
    worker->setParent(this);
    QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}

void ChessBoardWidget::notifyGameChanged() {
    if (gameChangedCallback_) {
        gameChangedCallback_(moveHistory_, gameStatus(), latestExplanation_);
    }
}

void ChessBoardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton) {
        arrowStart_ = squareAt(event->position());
        arrowPreview_ = arrowStart_;
        drawingArrow_ = arrowStart_ < 64;
        if (drawingArrow_) {
            arrowColor_ = event->modifiers().testFlag(Qt::ShiftModifier)
                ? QColor("#f0c419") : QColor("#28a745");
        }
        event->accept();
        update();
        return;
    }
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    if (engineThinking_ || (engineOpponentEnabled_ && position_.sideToMove() == Color::Black)) {
        event->accept();
        return;
    }

    if (!arrows_.isEmpty()) {
        arrows_.clear();
        update();
    }
    const Square clicked = squareAt(event->position());
    if (clicked >= 64) {
        selectedSquare_ = 64;
        selectedMoves_ = MoveList{};
        update();
        return;
    }

    const char clickedPiece = position_.pieceAt(clicked);
    if (clickedPiece != '.' &&
        isWhitePiece(clickedPiece) == (position_.sideToMove() == Color::White)) {
        selectSquare(clicked);
        dragStart_ = clicked;
        dragPosition_ = event->position();
        draggingPiece_ = false;
        dragMoved_ = false;
        event->accept();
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

void ChessBoardWidget::mouseMoveEvent(QMouseEvent* event) {
    if (drawingArrow_) {
        arrowPreview_ = squareAt(event->position());
        update();
        event->accept();
        return;
    }
    if (dragStart_ < 64 && (event->buttons() & Qt::LeftButton)) {
        dragPosition_ = event->position();
        draggingPiece_ = true;
        dragMoved_ = true;
        update();
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void ChessBoardWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton && drawingArrow_) {
        const Square destination = squareAt(event->position());
        if (destination < 64) {
            if (destination == arrowStart_) {
                auto it = std::find_if(arrows_.begin(), arrows_.end(),
                    [this](const BoardArrow& arrow) { return arrow.from == arrowStart_ && arrow.to == arrowStart_; });
                if (it == arrows_.end()) arrows_.push_back({arrowStart_, destination, arrowColor_});
                else arrows_.erase(it);
            } else {
                auto it = std::find_if(arrows_.begin(), arrows_.end(),
                    [this, destination](const BoardArrow& arrow) { return arrow.from == arrowStart_ && arrow.to == destination; });
                if (it == arrows_.end()) arrows_.push_back({arrowStart_, destination, arrowColor_});
                else arrows_.erase(it);
            }
        }
        drawingArrow_ = false;
        arrowStart_ = 64;
        arrowPreview_ = 64;
        update();
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && dragStart_ < 64) {
        const Square destination = squareAt(event->position());
        const bool moved = dragMoved_;
        draggingPiece_ = false;
        dragMoved_ = false;
        dragStart_ = 64;
        if (moved && destination < 64 && destination != selectedSquare_) {
            playSelectedMove(destination);
        } else if (moved) {
            selectSquare(64);
        }
        update();
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void ChessBoardWidget::drawArrow(QPainter& painter, Square from, Square to,
                                 const QColor& color, bool preview) const {
    if (from >= 64 || to >= 64) return;
    const QRectF board = boardRect();
    const qreal cell = board.width() / 8.0;
    const auto center = [board, cell](Square square) {
        return QPointF(board.left() + (fileOf(square) + 0.5) * cell,
                       board.top() + (7 - rankOf(square) + 0.5) * cell);
    };
    const QPointF start = center(from);
    const QPointF finish = center(to);
    QLineF line(start, finish);
    if (line.length() < 1.0) {
        painter.save();
        QColor fill = color; fill.setAlpha(preview ? 105 : 125);
        painter.setPen(Qt::NoPen);
        painter.setBrush(fill);
        painter.drawEllipse(start, cell * 0.27, cell * 0.27);
        painter.restore();
        return;
    }
    const QPointF direction((finish.x() - start.x()) / line.length(),
                            (finish.y() - start.y()) / line.length());
    const QPointF normal(-direction.y(), direction.x());
    const qreal shaft = cell * 0.17;
    const qreal headLength = cell * 0.34;
    const qreal headWidth = cell * 0.42;
    const QPointF tip = finish - direction * (cell * 0.08);
    const QPointF base = tip - direction * headLength;
    const QPointF tail = start + direction * (cell * 0.18);
    QPolygonF arrow;
    arrow << tail + normal * (shaft * 0.5)
          << base + normal * (shaft * 0.5)
          << base + normal * (headWidth * 0.5)
          << tip
          << base - normal * (headWidth * 0.5)
          << base - normal * (shaft * 0.5)
          << tail - normal * (shaft * 0.5);
    painter.save();
    QColor fill = color;
    fill.setAlpha(preview ? 145 : 165);
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawPolygon(arrow);
    painter.restore();
}

void ChessBoardWidget::drawPiece(QPainter& painter, const QRectF& square, char piece) const {
    const auto neo = neoPieces_.constFind(piece);
    if (neo != neoPieces_.cend() && !neo->isNull()) {
        painter.save();
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        const QRectF target = square.adjusted(square.width() * 0.025,
                                              square.height() * 0.025,
                                              -square.width() * 0.025,
                                              -square.height() * 0.025);
        painter.drawPixmap(target, *neo, neo->rect());
        painter.restore();
        return;
    }
    const bool white = isWhitePiece(piece);
    const char kind = static_cast<char>(white ? piece : piece - 'a' + 'A');
    const QColor body = white ? QColor(250, 249, 242) : QColor(48, 53, 62);
    const QColor edge = white ? QColor(104, 98, 88) : QColor(17, 20, 25);
    const QColor highlight = white ? QColor(255, 255, 255) : QColor(103, 111, 123);
    const qreal unit = square.width() / 100.0;

    painter.save();
    painter.translate(square.left() + square.width() * 0.07,
                      square.top() + square.height() * 0.04);
    painter.scale(unit * 0.86, unit * 0.91);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 62));
    painter.drawEllipse(QRectF(15, 88, 70, 8));

    QPainterPath silhouette;
    switch (kind) {
    case 'P':
        silhouette.moveTo(23, 84); silhouette.cubicTo(28, 75, 37, 71, 39, 62);
        silhouette.cubicTo(35, 57, 33, 51, 35, 45);
        silhouette.cubicTo(22, 28, 35, 13, 50, 13);
        silhouette.cubicTo(67, 13, 78, 30, 65, 45);
        silhouette.cubicTo(67, 53, 64, 59, 61, 63);
        silhouette.cubicTo(64, 72, 73, 76, 78, 84);
        silhouette.closeSubpath();
        break;
    case 'R':
        silhouette.moveTo(19, 84); silhouette.lineTo(26, 72); silhouette.lineTo(29, 37);
        silhouette.lineTo(22, 37); silhouette.lineTo(22, 19); silhouette.lineTo(35, 19);
        silhouette.lineTo(35, 29); silhouette.lineTo(45, 29); silhouette.lineTo(45, 19);
        silhouette.lineTo(55, 19); silhouette.lineTo(55, 29); silhouette.lineTo(65, 29);
        silhouette.lineTo(65, 19); silhouette.lineTo(78, 19); silhouette.lineTo(78, 37);
        silhouette.lineTo(71, 37); silhouette.lineTo(74, 72); silhouette.lineTo(81, 84);
        silhouette.closeSubpath();
        break;
    case 'N':
        silhouette.moveTo(19, 84); silhouette.cubicTo(28, 74, 31, 62, 35, 53);
        silhouette.cubicTo(25, 43, 30, 26, 42, 17);
        silhouette.cubicTo(48, 28, 55, 31, 64, 30);
        silhouette.cubicTo(76, 31, 82, 43, 76, 54);
        silhouette.lineTo(66, 58); silhouette.lineTo(69, 72); silhouette.lineTo(81, 84);
        silhouette.closeSubpath();
        break;
    case 'B':
        silhouette.moveTo(20, 84); silhouette.cubicTo(29, 73, 37, 67, 38, 56);
        silhouette.cubicTo(25, 43, 31, 20, 50, 15);
        silhouette.cubicTo(69, 20, 75, 43, 62, 56);
        silhouette.cubicTo(63, 67, 71, 73, 80, 84);
        silhouette.closeSubpath();
        break;
    case 'Q':
        silhouette.moveTo(17, 84); silhouette.cubicTo(27, 73, 33, 66, 34, 55);
        silhouette.lineTo(25, 30); silhouette.lineTo(42, 43); silhouette.lineTo(50, 18);
        silhouette.lineTo(58, 43); silhouette.lineTo(75, 30); silhouette.lineTo(66, 55);
        silhouette.cubicTo(67, 66, 73, 73, 83, 84);
        silhouette.closeSubpath();
        break;
    case 'K':
        silhouette.moveTo(17, 84); silhouette.cubicTo(27, 73, 34, 67, 35, 56);
        silhouette.lineTo(35, 44); silhouette.lineTo(43, 36); silhouette.lineTo(43, 27);
        silhouette.lineTo(35, 27); silhouette.lineTo(35, 20); silhouette.lineTo(43, 20);
        silhouette.lineTo(43, 10); silhouette.lineTo(57, 10); silhouette.lineTo(57, 20);
        silhouette.lineTo(65, 20); silhouette.lineTo(65, 27); silhouette.lineTo(57, 27);
        silhouette.lineTo(57, 36); silhouette.lineTo(65, 44); silhouette.lineTo(65, 56);
        silhouette.cubicTo(66, 67, 73, 73, 83, 84);
        silhouette.closeSubpath();
        break;
    default:
        painter.restore();
        return;
    }

    QLinearGradient material(18, 12, 82, 88);
    material.setColorAt(0.0, highlight);
    material.setColorAt(0.48, body);
    material.setColorAt(1.0, white ? QColor(207, 201, 187) : QColor(25, 29, 36));
    painter.setBrush(material);
    painter.setPen(QPen(edge, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(silhouette);

    // Distinctive Staunton details make the pieces readable at board scale.
    painter.setBrush(material);
    if (kind == 'P') {
        painter.drawEllipse(QRectF(35, 12, 30, 30));
    } else if (kind == 'N') {
        painter.setPen(QPen(edge, 2.0));
        painter.drawLine(QPointF(41, 29), QPointF(54, 42));
        painter.setPen(Qt::NoPen);
        painter.setBrush(white ? QColor(45, 43, 40) : QColor(230, 225, 214));
        painter.drawEllipse(QRectF(60, 40, 5, 5));
    } else if (kind == 'B') {
        painter.setPen(QPen(edge, 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(44, 25), QPointF(56, 43));
        painter.setPen(QPen(highlight, 1.4));
        painter.drawLine(QPointF(40, 48), QPointF(60, 48));
    } else if (kind == 'Q') {
        painter.setPen(Qt::NoPen);
        painter.setBrush(material);
        painter.drawEllipse(QRectF(19, 22, 12, 12));
        painter.drawEllipse(QRectF(44, 9, 12, 12));
        painter.drawEllipse(QRectF(69, 22, 12, 12));
    } else if (kind == 'K') {
        painter.setPen(QPen(edge, 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(50, 10), QPointF(50, 31));
        painter.drawLine(QPointF(40, 20), QPointF(60, 20));
    }

    painter.setBrush(material);
    painter.setPen(QPen(edge, 2.0));
    painter.drawRoundedRect(QRectF(14, 80, 72, 9), 3, 3);
    painter.restore();
}

void ChessBoardWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(28, 31, 38));

    const QRectF board = boardRect();
    const qreal cell = board.width() / 8.0;
    const QColor light(238, 238, 210);
    const QColor dark(118, 150, 86);
    const QColor selected(246, 220, 95, 165);
    const QColor moveDot(30, 39, 42, 125);

    for (int displayRank = 0; displayRank < 8; ++displayRank) {
        for (int file = 0; file < 8; ++file) {
            const int rank = 7 - displayRank;
            const Square square = makeSquare(file, rank);
            const QRectF cellRect(board.left() + file * cell,
                                  board.top() + displayRank * cell, cell, cell);
            painter.fillRect(cellRect, ((file + rank) % 2 == 0) ? dark : light);

            if (square == selectedSquare_) {
                painter.fillRect(cellRect, selected);
                painter.setPen(QPen(QColor(255, 245, 170), 2.5));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(cellRect.adjusted(1.0, 1.0, -1.0, -1.0));
            }

            const char piece = position_.pieceAt(square);
            if (piece != '.' && !(draggingPiece_ && square == dragStart_)) {
                drawPiece(painter, cellRect.adjusted(cell * 0.055, cell * 0.035,
                                                     -cell * 0.055, -cell * 0.035), piece);
            }
        }
    }

    for (const BoardArrow& arrow : arrows_) {
        drawArrow(painter, arrow.from, arrow.to, arrow.color);
    }
    if (drawingArrow_ && arrowStart_ < 64 && arrowPreview_ < 64) {
        drawArrow(painter, arrowStart_, arrowPreview_, arrowColor_, true);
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

    if (draggingPiece_ && dragStart_ < 64) {
        const char piece = position_.pieceAt(dragStart_);
        const auto neo = neoPieces_.constFind(piece);
        const qreal side = cell * 0.96;
        const QRectF target(dragPosition_.x() - side / 2.0,
                            dragPosition_.y() - side / 2.0, side, side);
        if (neo != neoPieces_.cend() && !neo->isNull()) {
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter.drawPixmap(target, *neo, neo->rect());
        } else {
            drawPiece(painter, target, piece);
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
