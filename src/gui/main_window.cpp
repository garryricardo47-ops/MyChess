#include "gui/main_window.h"

#include "gui/chess_board_widget.h"
#include "engine/game_review.h"
#include "gui/uci_chess_engine.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QColor>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QCheckBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QIcon>
#include <QLinearGradient>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QPointer>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>
#include <QProgressBar>
#include <QSettings>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <array>
#include <cmath>
#include <utility>
#include <filesystem>
#include <map>
#include <vector>

namespace mychess::gui {

using imperion::GameReview;
using imperion::GameReviewReport;
using imperion::MoveClassification;
using imperion::MoveReview;


namespace {

QColor classificationColor(MoveClassification classification) {
    switch (classification) {
    case MoveClassification::Brilliant: return QColor("#53c9d2");
    case MoveClassification::Great: return QColor("#91c957");
    case MoveClassification::Tricky: return QColor("#b69af0");
    case MoveClassification::Best: return QColor("#8fca68");
    case MoveClassification::Excellent: return QColor("#a6c978");
    case MoveClassification::Good: return QColor("#b5c5a5");
    case MoveClassification::Book: return QColor("#d8b86c");
    case MoveClassification::Inaccuracy: return QColor("#e3c34f");
    case MoveClassification::Mistake: return QColor("#e89a4b");
    case MoveClassification::Miss: return QColor("#e77b72");
    case MoveClassification::Blunder: return QColor("#ed626b");
    }
    return QColor("#b7c0cb");
}

QIcon classificationIcon(MoveClassification classification) {
    const QColor color = classificationColor(classification);

    // Paint at 2x device resolution so the small table badges remain crisp on
    // high-DPI displays. The icon's logical canvas is 48 x 48.
    QPixmap pixmap(96, 96);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QColor surface = color;
    surface.setAlpha(24);
    QColor outline = color;
    outline.setAlpha(118);

    // A soft rounded-square badge gives every classification the same visual
    // foundation while leaving the central silhouette unique.
    painter.setPen(QPen(outline, 1.15));
    painter.setBrush(surface);
    painter.drawRoundedRect(QRectF(2.5, 2.5, 43.0, 43.0), 12.0, 12.0);

    const QPen glyphPen(color, 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(glyphPen);
    painter.setBrush(Qt::NoBrush);

    switch (classification) {
    case MoveClassification::Brilliant: {
        // Faceted diamond with a bright inner facet.
        QPainterPath gem;
        gem.moveTo(24.0, 8.0);
        gem.lineTo(36.0, 20.0);
        gem.lineTo(24.0, 39.0);
        gem.lineTo(12.0, 20.0);
        gem.closeSubpath();
        painter.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
        painter.drawPath(gem);

        QPainterPath facet;
        facet.moveTo(17.0, 20.0);
        facet.lineTo(31.0, 20.0);
        facet.lineTo(24.0, 32.0);
        facet.closeSubpath();
        QColor highlight("#eaffff");
        highlight.setAlpha(225);
        painter.setPen(Qt::NoPen);
        painter.setBrush(highlight);
        painter.drawPath(facet);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 1.4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(17.0, 20.0), QPointF(24.0, 8.0));
        painter.drawLine(QPointF(31.0, 20.0), QPointF(24.0, 8.0));
        break;
    }
    case MoveClassification::Great: {
        // A bold five-point star with a small glint.
        QPolygonF star;
        constexpr double pi = 3.14159265358979323846;
        for (int i = 0; i < 10; ++i) {
            const double angle = -pi / 2.0 + static_cast<double>(i) * pi / 5.0;
            const double radius = i % 2 == 0 ? 14.0 : 6.2;
            star << QPointF(23.0 + std::cos(angle) * radius,
                            24.0 + std::sin(angle) * radius);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPolygon(star);
        painter.setPen(QPen(QColor("#f4ffe8"), 1.8, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(35.0, 8.0), QPointF(35.0, 15.0));
        painter.drawLine(QPointF(31.5, 11.5), QPointF(38.5, 11.5));
        break;
    }
    case MoveClassification::Tricky: {
        // A branching tactical route: one line forks into two continuations.
        QPainterPath route;
        route.moveTo(11.0, 36.0);
        route.cubicTo(11.0, 27.0, 17.0, 25.0, 23.0, 23.0);
        route.cubicTo(29.0, 21.0, 31.0, 15.0, 37.0, 11.0);
        painter.drawPath(route);

        QPainterPath branch;
        branch.moveTo(23.0, 23.0);
        branch.cubicTo(28.0, 25.0, 31.0, 30.0, 36.0, 35.0);
        painter.drawPath(branch);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(11.0, 36.0), 3.0, 3.0);
        painter.drawEllipse(QPointF(37.0, 11.0), 3.0, 3.0);
        painter.drawEllipse(QPointF(36.0, 35.0), 3.0, 3.0);
        break;
    }
    case MoveClassification::Best: {
        // The strongest endorsement: a filled medallion with a clear tick.
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QRectF(9.0, 9.0, 30.0, 30.0));
        painter.setPen(QPen(QColor("#17251a"), 3.6, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(16.0, 24.0), QPointF(21.5, 29.0));
        painter.drawLine(QPointF(21.5, 29.0), QPointF(32.0, 17.0));
        break;
    }
    case MoveClassification::Excellent: {
        // An open, double-weight ring around the tick: excellent but not the
        // engine's single top choice.
        painter.setPen(QPen(color, 2.4, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(QRectF(9.0, 9.0, 30.0, 30.0), 35 * 16, 290 * 16);
        painter.setPen(QPen(color, 3.0, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(15.0, 24.0), QPointF(21.0, 30.0));
        painter.drawLine(QPointF(21.0, 30.0), QPointF(33.0, 16.5));
        break;
    }
    case MoveClassification::Good: {
        // Quiet, confident check mark without the stronger Best / Excellent
        // framing.
        painter.setPen(QPen(color, 3.5, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(12.0, 24.0), QPointF(20.0, 32.0));
        painter.drawLine(QPointF(20.0, 32.0), QPointF(36.0, 15.0));
        break;
    }
    case MoveClassification::Book: {
        // Open-book silhouette with page details.
        QPainterPath book;
        book.moveTo(8.5, 12.0);
        book.cubicTo(14.0, 9.5, 19.0, 11.0, 24.0, 15.0);
        book.cubicTo(29.0, 11.0, 34.0, 9.5, 39.5, 12.0);
        book.lineTo(39.5, 34.0);
        book.cubicTo(33.0, 31.0, 28.0, 32.0, 24.0, 37.0);
        book.cubicTo(20.0, 32.0, 15.0, 31.0, 8.5, 34.0);
        book.closeSubpath();
        painter.drawPath(book);
        painter.drawLine(QPointF(24.0, 15.0), QPointF(24.0, 37.0));
        painter.drawLine(QPointF(13.0, 17.0), QPointF(19.0, 18.0));
        painter.drawLine(QPointF(29.0, 18.0), QPointF(35.0, 17.0));
        break;
    }
    case MoveClassification::Inaccuracy: {
        // Caution triangle and a deliberately prominent exclamation mark.
        QPolygonF warning;
        warning << QPointF(24.0, 8.0) << QPointF(40.0, 37.0) << QPointF(8.0, 37.0);
        painter.setPen(QPen(color, 2.5, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
        painter.setBrush(surface);
        painter.drawPolygon(warning);
        painter.setPen(QPen(color, 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(24.0, 17.0), QPointF(24.0, 27.0));
        painter.setBrush(color);
        painter.drawEllipse(QPointF(24.0, 32.0), 1.8, 1.8);
        break;
    }
    case MoveClassification::Mistake: {
        // A question mark inside a compact warning diamond.
        QPainterPath diamond;
        diamond.moveTo(24.0, 8.0);
        diamond.lineTo(39.0, 24.0);
        diamond.lineTo(24.0, 40.0);
        diamond.lineTo(9.0, 24.0);
        diamond.closeSubpath();
        painter.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::SquareCap, Qt::RoundJoin));
        painter.drawPath(diamond);
        QFont font = painter.font();
        font.setBold(true);
        font.setPointSizeF(19.0);
        painter.setFont(font);
        painter.drawText(QRectF(14.0, 11.0, 20.0, 27.0),
                         Qt::AlignCenter, QStringLiteral("?"));
        break;
    }
    case MoveClassification::Miss: {
        // A target with the shot visibly passing outside its center.
        painter.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawEllipse(QRectF(10.0, 10.0, 27.0, 27.0));
        painter.drawEllipse(QRectF(18.0, 18.0, 11.0, 11.0));
        painter.drawLine(QPointF(31.0, 11.0), QPointF(39.0, 5.0));
        painter.drawLine(QPointF(35.0, 5.0), QPointF(39.0, 5.0));
        painter.drawLine(QPointF(39.0, 5.0), QPointF(39.0, 9.0));
        break;
    }
    case MoveClassification::Blunder: {
        // A sharp falling bolt, intentionally heavier than the positive icons.
        QPainterPath bolt;
        bolt.moveTo(27.0, 6.0);
        bolt.lineTo(13.0, 25.0);
        bolt.lineTo(22.0, 25.0);
        bolt.lineTo(18.0, 42.0);
        bolt.lineTo(36.0, 19.0);
        bolt.lineTo(26.0, 19.0);
        bolt.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPath(bolt);
        break;
    }
    }

    return QIcon(pixmap);
}

class EvaluationGraphWidget final : public QWidget {
public:
    explicit EvaluationGraphWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(148);
        setMaximumHeight(170);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setWhiteScores(std::vector<double> scores) {
        scores_ = std::move(scores);
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF card = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setPen(QPen(QColor("#303b48"), 1.0));
        painter.setBrush(QColor("#202731"));
        painter.drawRoundedRect(card, 12.0, 12.0);

        painter.setPen(QColor("#dce5ee"));
        QFont titleFont = painter.font();
        titleFont.setBold(true);
        titleFont.setPointSize(9);
        painter.setFont(titleFont);
        painter.drawText(QRectF(16.0, 9.0, width() - 32.0, 18.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("EVALUATION SWING"));
        painter.setPen(QColor("#8795a5"));
        QFont subtitleFont = painter.font();
        subtitleFont.setBold(false);
        subtitleFont.setPointSize(8);
        painter.setFont(subtitleFont);
        painter.drawText(QRectF(width() - 170.0, 9.0, 154.0, 18.0),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QStringLiteral("WHITE'S PERSPECTIVE"));

        const QRectF plot = QRectF(rect()).adjusted(48.0, 38.0, -18.0, -20.0);
        if (plot.width() <= 0.0 || plot.height() <= 0.0) return;

        const auto yFor = [&plot](double score) {
            const double bounded = std::clamp(score, -800.0, 800.0);
            return plot.center().y() - (bounded / 800.0) * (plot.height() / 2.0);
        };

        painter.setPen(QPen(QColor("#394654"), 1.0, Qt::DashLine));
        for (const double level : {-800.0, -400.0, 0.0, 400.0, 800.0}) {
            const qreal y = yFor(level);
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }

        painter.setPen(QColor("#8e9baa"));
        painter.drawText(QRectF(7.0, plot.top() - 7.0, 34.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("+8"));
        painter.drawText(QRectF(7.0, plot.center().y() - 7.0, 34.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("0"));
        painter.drawText(QRectF(7.0, plot.bottom() - 7.0, 34.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("−8"));

        if (scores_.empty()) {
            painter.setPen(QColor("#9da9b7"));
            painter.drawText(plot, Qt::AlignCenter, QStringLiteral("No evaluation data"));
            return;
        }

        QPainterPath linePath;
        for (std::size_t i = 0; i < scores_.size(); ++i) {
            const qreal x = scores_.size() == 1
                ? plot.center().x()
                : plot.left() + static_cast<qreal>(i) * plot.width() /
                    static_cast<qreal>(scores_.size() - 1);
            const QPointF point(x, yFor(scores_[i]));
            if (i == 0) linePath.moveTo(point);
            else linePath.lineTo(point);
        }

        QPainterPath areaPath = linePath;
        const qreal lastX = scores_.size() == 1 ? plot.center().x() : plot.right();
        const qreal firstX = scores_.size() == 1 ? plot.center().x() : plot.left();
        areaPath.lineTo(lastX, plot.bottom());
        areaPath.lineTo(firstX, plot.bottom());
        areaPath.closeSubpath();
        QLinearGradient fill(plot.topLeft(), plot.bottomLeft());
        fill.setColorAt(0.0, QColor(145, 201, 98, 72));
        fill.setColorAt(1.0, QColor(145, 201, 98, 3));
        painter.setPen(Qt::NoPen);
        painter.setBrush(fill);
        painter.drawPath(areaPath);

        QLinearGradient lineColor(plot.topLeft(), plot.bottomLeft());
        lineColor.setColorAt(0.0, QColor("#a6d86d"));
        lineColor.setColorAt(1.0, QColor("#79b65d"));
        painter.setPen(QPen(QBrush(lineColor), 2.6, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(linePath);

        const double lastScore = scores_.back();
        const QPointF lastPoint(lastX, yFor(lastScore));
        painter.setPen(QPen(QColor("#d6edb7"), 2.0));
        painter.setBrush(QColor("#8fc75f"));
        painter.drawEllipse(lastPoint, 4.0, 4.0);
    }

private:
    std::vector<double> scores_{0.0};
};

QString reviewMoveNotation(const MoveReview& move, const Position& before) {
    const char rawPiece = before.pieceAt(move.played.from);
    const char piece = rawPiece >= 'a' && rawPiece <= 'z'
        ? static_cast<char>(rawPiece - 'a' + 'A') : rawPiece;

    // Pawn moves use familiar SAN (e4, exd5, e8=Q). Castling also keeps O-O / O-O-O.
    if (piece == 'P' ||
        (piece == 'K' &&
         std::abs(mychess::fileOf(move.played.to) - mychess::fileOf(move.played.from)) == 2)) {
        return QString::fromStdString(move.san);
    }

    const auto squareName = [](mychess::Square square) {
        QString result;
        result += QChar(static_cast<ushort>('a' + mychess::fileOf(square)));
        result += QChar(static_cast<ushort>('1' + mychess::rankOf(square)));
        return result;
    };

    QString notation(QChar(static_cast<ushort>(piece)));
    notation += squareName(move.played.from);
    if (before.pieceAt(move.played.to) != '.') notation += QLatin1Char('x');
    notation += squareName(move.played.to);

    // Preserve check and checkmate suffixes from the SAN generated by the analyzer.
    if (!move.san.empty() && (move.san.back() == '+' || move.san.back() == '#')) {
        notation += QLatin1Char(move.san.back());
    }
    return notation;
}

} // namespace


MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("MyChess — IMPERION"));
    resize(1180, 790);
    setMinimumSize(940, 680);

    auto* central = new QWidget(this);
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(26);

    board_ = new ChessBoardWidget(central);
    root->addWidget(board_, 1);

    auto* panel = new QWidget(central);
    panel->setFixedWidth(330);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(0, 8, 0, 8);
    panelLayout->setSpacing(13);

    auto* title = new QLabel(QStringLiteral("IMPERION"), panel);
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setStyleSheet(QStringLiteral("color: #f3e8d0; letter-spacing: 3px;"));

    auto* subtitle = new QLabel(QStringLiteral("THE MYCHESS ENGINE"), panel);
    subtitle->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 12px;"));

    auto* engineOpponent = new QCheckBox(QStringLiteral("Play against IMPERION"), panel);
    engineOpponent->setCursor(Qt::PointingHandCursor);
    engineOpponent->setStyleSheet(QStringLiteral("color: #e8e2d5; spacing: 8px;"));
    QObject::connect(engineOpponent, &QCheckBox::toggled,
                     board_, &ChessBoardWidget::setEngineOpponentEnabled);

    auto* statusCaption = new QLabel(QStringLiteral("GAME STATUS"), panel);
    statusCaption->setStyleSheet(QStringLiteral(
        "color: #929baa; font-size: 10px; font-weight: 700; letter-spacing: 1px;"));
    statusLabel_ = new QLabel(QStringLiteral("White to move"), panel);
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet(QStringLiteral(
        "color: #f3e8d0; background: #343a45; border-radius: 8px; padding: 12px;"));

    auto* explanationCaption = new QLabel(QStringLiteral("MOVE EXPLANATION"), panel);
    explanationCaption->setStyleSheet(QStringLiteral(
        "color: #b9c6a4; font-size: 10px; font-weight: 700; letter-spacing: 1px;"));
    explanationLabel_ = new QLabel(
        QStringLiteral("Welcome to MyChess. Select a piece to explore its legal moves."), panel);
    explanationLabel_->setWordWrap(true);
    explanationLabel_->setMinimumHeight(112);
    explanationLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    explanationLabel_->setStyleSheet(QStringLiteral(
        "color: #e8e2d5; background: #2a302b; border: 1px solid #465343;"
        " border-radius: 9px; padding: 12px;"));

    auto* reviewCaption = new QLabel(QStringLiteral("GAME REVIEW"), panel);
    reviewCaption->setStyleSheet(QStringLiteral(
        "color: #b9c6a4; font-size: 10px; font-weight: 700; letter-spacing: 1px;"));

    auto* reviewEngineLabel = new QLabel(QStringLiteral("Review engine"), panel);
    reviewEngineLabel->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 11px;"));
    reviewEngine_ = new QComboBox(panel);
    reviewEngine_->addItem(QStringLiteral("Lite Review — Mite (~115 KB)"), QStringLiteral("mite"));
    reviewEngine_->addItem(QStringLiteral("Deep Review — Stockfish 19 (~80 MB)"), QStringLiteral("stockfish19"));
    reviewEngine_->setCurrentIndex(0);
    reviewEngine_->setStyleSheet(QStringLiteral(
        "QComboBox { background: #252a33; color: #e8e2d5; border: 1px solid #3b424e;"
        " border-radius: 6px; padding: 6px; }"
        "QComboBox QAbstractItemView { background: #252a33; color: #e8e2d5; }"));

    auto* reviewDepthLabel = new QLabel(QStringLiteral("Analysis depth"), panel);
    reviewDepthLabel->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 11px;"));
    reviewDepth_ = new QComboBox(panel);
    auto updateReviewDepths = [this](int) {
        const int previousDepth = reviewDepth_->currentData().toInt();
        const bool deep = reviewEngine_->currentData().toString() == QStringLiteral("stockfish19");
        reviewDepth_->clear();
        if (deep) {
            reviewDepth_->addItem(QStringLiteral("Depth 12 — quick"), 12);
            reviewDepth_->addItem(QStringLiteral("Depth 14 — standard"), 14);
            reviewDepth_->addItem(QStringLiteral("Depth 16 — deeper"), 16);
        } else {
            reviewDepth_->addItem(QStringLiteral("Depth 8 — quick"), 8);
            reviewDepth_->addItem(QStringLiteral("Depth 10 — standard"), 10);
            reviewDepth_->addItem(QStringLiteral("Depth 12 — deeper"), 12);
        }
        const int oldIndex = reviewDepth_->findData(previousDepth);
        reviewDepth_->setCurrentIndex(oldIndex >= 0 ? oldIndex : 1);
    };
    updateReviewDepths(0);
    QObject::connect(reviewEngine_, qOverload<int>(&QComboBox::currentIndexChanged),
                     this, updateReviewDepths);
    reviewDepth_->setStyleSheet(QStringLiteral(
        "QComboBox { background: #252a33; color: #e8e2d5; border: 1px solid #3b424e;"
        " border-radius: 6px; padding: 6px; }"
        "QComboBox QAbstractItemView { background: #252a33; color: #e8e2d5; }"));

    reviewButton_ = new QPushButton(QStringLiteral("Review game"), panel);
    reviewButton_->setCursor(Qt::PointingHandCursor);
    reviewButton_->setMinimumHeight(38);
    reviewButton_->setStyleSheet(QStringLiteral(
        "QPushButton { background: #b9c6a4; color: #20271b; border: 0;"
        " border-radius: 8px; font-weight: 700; }"
        "QPushButton:hover { background: #cbd5ba; }"
        "QPushButton:disabled { background: #545d50; color: #aab1a1; }"));
    QObject::connect(reviewButton_, &QPushButton::clicked, this,
                     [this] { startGameReview(); });

    auto* historyCaption = new QLabel(QStringLiteral("MOVE HISTORY"), panel);
    historyCaption->setStyleSheet(QStringLiteral(
        "color: #929baa; font-size: 10px; font-weight: 700; letter-spacing: 1px;"));
    moveList_ = new QListWidget(panel);
    moveList_->setAlternatingRowColors(true);
    moveList_->setStyleSheet(QStringLiteral(
        "QListWidget { background: #252a33; color: #e8e2d5; border: 1px solid #3b424e;"
        " border-radius: 8px; padding: 5px; }"
        "QListWidget::item { padding: 7px; }"
        "QListWidget::item:alternate { background: #2c323d; }"));

    auto* newGame = new QPushButton(QStringLiteral("New game"), panel);
    newGame->setCursor(Qt::PointingHandCursor);
    newGame->setMinimumHeight(42);
    newGame->setStyleSheet(QStringLiteral(
        "QPushButton { background: #81b64c; color: #172016; border: 0;"
        " border-radius: 8px; font-weight: 700; }"
        "QPushButton:hover { background: #95c65c; }"
        "QPushButton:pressed { background: #6f9f3f; }"));
    QObject::connect(newGame, &QPushButton::clicked, board_, [this] {
        board_->resetGame();
    });

    auto* hint = new QLabel(
        QStringLiteral("Left-click to move. Right-drag to draw a green arrow; hold Shift for a yellow arrow. Left-click clears arrows."),
        panel);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 11px;"));

    panelLayout->addWidget(title);
    panelLayout->addWidget(subtitle);
    panelLayout->addWidget(engineOpponent);
    panelLayout->addSpacing(7);
    panelLayout->addWidget(statusCaption);
    panelLayout->addWidget(statusLabel_);
    panelLayout->addWidget(explanationCaption);
    panelLayout->addWidget(explanationLabel_);
    panelLayout->addWidget(reviewCaption);
    panelLayout->addWidget(reviewEngineLabel);
    panelLayout->addWidget(reviewEngine_);
    panelLayout->addWidget(reviewDepthLabel);
    panelLayout->addWidget(reviewDepth_);
    panelLayout->addWidget(reviewButton_);
    panelLayout->addWidget(historyCaption);
    panelLayout->addWidget(moveList_, 1);
    panelLayout->addWidget(newGame);
    panelLayout->addWidget(hint);

    root->addWidget(panel);
    setCentralWidget(central);
    setStyleSheet(QStringLiteral("QMainWindow, QWidget { background: #1c1f26; color: #e8e2d5; }"));

    board_->setGameChangedCallback(
        [this](const QStringList& moves, const QString& status, const QString& explanation) {
            statusLabel_->setText(status);
            explanationLabel_->setText(explanation);
            moveList_->clear();
            moveList_->addItems(moves);
            if (!moves.isEmpty()) {
                moveList_->scrollToBottom();
            }
        });
}


MainWindow::~MainWindow() {
    const auto workers = findChildren<QThread*>(QString(), Qt::FindDirectChildrenOnly);
    for (QThread* worker : workers) {
        if (worker->isRunning()) worker->wait();
    }
}

void MainWindow::startGameReview() {
    if (reviewRunning_) return;

    const std::vector<Position> positions = board_->positionHistory();
    const std::vector<Move> moves = board_->playedMoves();
    if (moves.empty()) {
        QMessageBox::information(this, QStringLiteral("IMPERION Game Review"),
                                 QStringLiteral("Play at least one move before reviewing the game."));
        return;
    }

    const int depth = reviewDepth_->currentData().toInt();
    const bool useStockfish = reviewEngine_->currentData().toString() == QStringLiteral("stockfish19");
    const UciEngineKind engineKind = useStockfish
        ? UciEngineKind::Stockfish19 : UciEngineKind::Mite;
    const QString engineName = useStockfish ? QStringLiteral("Stockfish 19")
                                            : QStringLiteral("Mite");
    const QString engineSettingKey = useStockfish
        ? QStringLiteral("engines/stockfish19Path") : QStringLiteral("engines/mitePath");
#ifdef Q_OS_WIN
    const QString bundledEnginePath = QCoreApplication::applicationDirPath() +
        (useStockfish ? QStringLiteral("/stockfish/stockfish.exe")
                      : QStringLiteral("/mite/Mite.exe"));
    const QString fileFilter = QStringLiteral("Windows executable (*.exe);;All files (*.*)");
#else
    const QString bundledEnginePath = QCoreApplication::applicationDirPath() +
        (useStockfish ? QStringLiteral("/stockfish/stockfish")
                      : QStringLiteral("/mite/Mite"));
    const QString fileFilter = QStringLiteral("All files (*)");
#endif
    QSettings settings(QStringLiteral("MyChess"), QStringLiteral("MyChess"));
    QString selectedEnginePath = settings.value(engineSettingKey, bundledEnginePath).toString();

    if (!QFileInfo::exists(selectedEnginePath)) {
        QMessageBox setup(this);
        setup.setIcon(QMessageBox::Information);
        setup.setWindowTitle(QStringLiteral("%1 is not installed").arg(engineName));
        setup.setText(useStockfish
            ? QStringLiteral("Deep Review requires Stockfish 19.")
            : QStringLiteral("Lite Review requires the compact Mite engine."));
        setup.setInformativeText(
            QStringLiteral("Expected location: %1\n\n"
                           "You can also locate an existing %2 executable.")
                .arg(bundledEnginePath, engineName));
        auto* locateButton = setup.addButton(
            QStringLiteral("Locate %1...").arg(engineName), QMessageBox::AcceptRole);
        setup.addButton(QMessageBox::Cancel);
        setup.exec();
        if (setup.clickedButton() != locateButton) return;

        selectedEnginePath = QFileDialog::getOpenFileName(
            this, QStringLiteral("Select %1").arg(engineName),
            QCoreApplication::applicationDirPath(), fileFilter);
        if (selectedEnginePath.isEmpty()) return;
        settings.setValue(engineSettingKey, selectedEnginePath);
    }

    const std::filesystem::path openingsDirectory =
        std::filesystem::path(QCoreApplication::applicationDirPath().toStdWString()) /
        "assets" / "openings";

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("IMPERION — Game Review"));
    dialog.setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    dialog.resize(1240, 850);
    dialog.setMinimumSize(1000, 700);
    dialog.setStyleSheet(QStringLiteral(
        "QDialog { background: #171c23; color: #e7edf4; }"
        "QLabel { color: #dce4ed; }"
        "QPushButton { background: #303b48; color: #e8eef5; border: 1px solid #465465;"
        " border-radius: 7px; padding: 8px 18px; font-weight: 600; }"
        "QPushButton:hover { background: #3b4857; border-color: #65778b; }"
        "QPushButton:pressed { background: #26313d; }"));

    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(22, 18, 22, 16);
    layout->setSpacing(12);

    auto* hero = new QFrame(&dialog);
    hero->setObjectName(QStringLiteral("reviewHero"));
    hero->setStyleSheet(QStringLiteral(
        "QFrame#reviewHero { background: #202832; border: 1px solid #354251; border-radius: 12px; }"));
    auto* heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(18, 14, 18, 14);
    heroLayout->setSpacing(16);

    auto* headingStack = new QVBoxLayout();
    headingStack->setSpacing(3);
    auto* eyebrow = new QLabel(useStockfish
        ? QStringLiteral("STOCKFISH 19  /  DEEP REVIEW")
        : QStringLiteral("MITE  /  LITE REVIEW"), hero);
    eyebrow->setStyleSheet(QStringLiteral(
        "color: #91b86e; font-size: 9px; font-weight: 800; letter-spacing: 1.8px;"));
    auto* heading = new QLabel(QStringLiteral("Game review"), hero);
    QFont headingFont = heading->font();
    headingFont.setPointSize(22);
    headingFont.setBold(true);
    heading->setFont(headingFont);
    heading->setStyleSheet(QStringLiteral("color: #f1f5f9;"));
    auto* subheading = new QLabel(
        QStringLiteral("Understand every decision. Find the turning points. Improve your next game."),
        hero);
    subheading->setStyleSheet(QStringLiteral("color: #9eacba; font-size: 11px;"));
    headingStack->addWidget(eyebrow);
    headingStack->addWidget(heading);
    headingStack->addWidget(subheading);
    heroLayout->addLayout(headingStack, 1);

    auto* depthChip = new QLabel(QStringLiteral("%1  ·  DEPTH %2").arg(engineName.toUpper(), QString::number(depth)), hero);
    depthChip->setAlignment(Qt::AlignCenter);
    depthChip->setStyleSheet(QStringLiteral(
        "color: #c7d5e4; background: #2b3744; border: 1px solid #435365;"
        " border-radius: 8px; padding: 8px 12px; font-size: 10px; font-weight: 700;"));
    heroLayout->addWidget(depthChip, 0, Qt::AlignVCenter);
    layout->addWidget(hero);

    auto* progressPanel = new QWidget(&dialog);
    auto* progressLayout = new QHBoxLayout(progressPanel);
    progressLayout->setContentsMargins(2, 0, 2, 0);
    progressLayout->setSpacing(12);
    auto* progressText = new QLabel(QStringLiteral("Preparing analysis..."), progressPanel);
    progressText->setMinimumWidth(190);
    progressText->setStyleSheet(QStringLiteral("color: #9eacba; font-size: 10px;"));
    auto* progress = new QProgressBar(progressPanel);
    progress->setRange(0, static_cast<int>(moves.size()));
    progress->setValue(0);
    progress->setTextVisible(false);
    progress->setFixedHeight(7);
    progress->setStyleSheet(QStringLiteral(
        "QProgressBar { background: #2a333e; border: none; border-radius: 3px; }"
        "QProgressBar::chunk { background: #91c85f; border-radius: 3px; }"));
    progressLayout->addWidget(progressText);
    progressLayout->addWidget(progress, 1);
    layout->addWidget(progressPanel);

    auto makeMetricCard = [&dialog](const QString& title, const QString& initialValue,
                                    const QString& accent) {
        auto* card = new QFrame(&dialog);
        card->setObjectName(QStringLiteral("reviewMetric"));
        card->setMinimumHeight(82);
        card->setStyleSheet(QStringLiteral(
            "QFrame#reviewMetric { background: #202832; border: 1px solid #344150; border-radius: 10px; }"));
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(13, 10, 13, 10);
        cardLayout->setSpacing(4);
        auto* label = new QLabel(title.toUpper(), card);
        label->setStyleSheet(QStringLiteral(
            "color: #8998a8; font-size: 8px; font-weight: 800; letter-spacing: 1.1px;"));
        auto* value = new QLabel(initialValue, card);
        value->setWordWrap(true);
        value->setStyleSheet(QStringLiteral("color: %1; font-size: 17px; font-weight: 700;").arg(accent));
        cardLayout->addWidget(label);
        cardLayout->addWidget(value, 1, Qt::AlignVCenter);
        return std::pair<QFrame*, QLabel*>{card, value};
    };

    auto* metricsPanel = new QWidget(&dialog);
    auto* metricsLayout = new QHBoxLayout(metricsPanel);
    metricsLayout->setContentsMargins(0, 0, 0, 0);
    metricsLayout->setSpacing(9);

    const auto [openingCard, openingValue] =
        makeMetricCard(QStringLiteral("Opening"), QStringLiteral("Identifying..."), "#e8d6a6");
    const auto [pliesCard, pliesValue] =
        makeMetricCard(QStringLiteral("Moves analyzed"), QString::number(static_cast<qulonglong>(moves.size())), "#edf3f8");
    const auto [whiteCard, whiteValue] =
        makeMetricCard(QStringLiteral("White precision"), QStringLiteral("—"), "#a7d77b");
    const auto [blackCard, blackValue] =
        makeMetricCard(QStringLiteral("Black precision"), QStringLiteral("—"), "#9fc6eb");
    const auto [nodesCard, nodesValue] =
        makeMetricCard(QStringLiteral("Search nodes"), QStringLiteral("—"), "#c5b4ef");
    metricsLayout->addWidget(openingCard, 2);
    metricsLayout->addWidget(pliesCard, 1);
    metricsLayout->addWidget(whiteCard, 1);
    metricsLayout->addWidget(blackCard, 1);
    metricsLayout->addWidget(nodesCard, 1);
    layout->addWidget(metricsPanel);

    auto* graph = new EvaluationGraphWidget(&dialog);
    layout->addWidget(graph);

    auto* movesHeader = new QHBoxLayout();
    auto* movesTitle = new QLabel(QStringLiteral("MOVE-BY-MOVE REVIEW"), &dialog);
    movesTitle->setStyleSheet(QStringLiteral(
        "color: #dfe7ef; font-size: 10px; font-weight: 800; letter-spacing: 1.2px;"));
    auto* moveCount = new QLabel(QStringLiteral("%1 plies").arg(moves.size()), &dialog);
    moveCount->setStyleSheet(QStringLiteral("color: #8291a1; font-size: 10px;"));
    movesHeader->addWidget(movesTitle);
    movesHeader->addStretch(1);
    movesHeader->addWidget(moveCount);
    layout->addLayout(movesHeader);

    auto* table = new QTableWidget(&dialog);
    table->setColumnCount(8);
    table->setHorizontalHeaderLabels({
        QStringLiteral("#"), QStringLiteral("Side"), QStringLiteral("Move (from → to)"),
        QStringLiteral("Move rating"), QStringLiteral("Best move"),
        QStringLiteral("EP loss"), QStringLiteral("Evaluation"),
        QStringLiteral("Why it matters")
    });
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setWordWrap(true);
    table->setIconSize(QSize(29, 29));
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(52);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->setColumnWidth(0, 54);
    table->setColumnWidth(1, 70);
    table->setColumnWidth(2, 72);
    table->setColumnWidth(3, 154);
    table->setColumnWidth(4, 84);
    table->setColumnWidth(5, 78);
    table->setColumnWidth(6, 112);
    table->setStyleSheet(QStringLiteral(
        "QTableWidget { background: #1c232c; alternate-background-color: #222b35;"
        " color: #dce4ed; border: 1px solid #344150; border-radius: 9px;"
        " outline: 0; selection-background-color: #344b5e; selection-color: #ffffff; }"
        "QHeaderView::section { background: #283440; color: #95a5b5; padding: 10px 7px;"
        " border: none; border-bottom: 1px solid #3b4a59; font-size: 8px;"
        " font-weight: 800; letter-spacing: 0.7px; }"
        "QTableWidget::item { padding: 6px 7px; border: none; }"
        "QTableWidget::item:selected { background: #344b5e; }"
        "QScrollBar:vertical { background: #1c232c; width: 10px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #455464; border-radius: 4px; min-height: 24px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"));
    layout->addWidget(table, 1);

    auto* counts = new QLabel(QStringLiteral("MOVE QUALITY  ·  Waiting for analysis"), &dialog);
    counts->setWordWrap(true);
    counts->setStyleSheet(QStringLiteral(
        "color: #aab7c5; background: #202832; border: 1px solid #344150;"
        " border-radius: 8px; padding: 9px 12px; font-size: 9px;"));
    layout->addWidget(counts);

    auto* disclaimer = new QLabel(&dialog);
    disclaimer->setWordWrap(true);
    disclaimer->setStyleSheet(QStringLiteral("color: #778696; font-size: 9px;"));
    layout->addWidget(disclaimer);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Close)->setDefault(true);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    layout->addWidget(buttons);

    QPointer<QDialog> dialogPointer(&dialog);
    QPointer<QLabel> progressTextPointer(progressText);
    QPointer<QProgressBar> progressPointer(progress);
    QPointer<QLabel> openingValuePointer(openingValue);
    QPointer<QLabel> pliesValuePointer(pliesValue);
    QPointer<QLabel> whiteValuePointer(whiteValue);
    QPointer<QLabel> blackValuePointer(blackValue);
    QPointer<QLabel> nodesValuePointer(nodesValue);
    QPointer<EvaluationGraphWidget> graphPointer(graph);
    QPointer<QTableWidget> tablePointer(table);
    QPointer<QLabel> countsPointer(counts);
    QPointer<QLabel> disclaimerPointer(disclaimer);

    reviewRunning_ = true;
    reviewButton_->setEnabled(false);

    QThread* worker = QThread::create(
        [this, positions, moves, depth, openingsDirectory, selectedEnginePath, engineKind, engineName,
         progressTextPointer, progressPointer, dialogPointer,
         openingValuePointer, pliesValuePointer, whiteValuePointer,
         blackValuePointer, nodesValuePointer, graphPointer,
         tablePointer, countsPointer, disclaimerPointer] {
            GameReview analyzer;
            UciChessEngine analysisEngine(selectedEnginePath, engineKind);
            const GameReviewReport report = analyzer.analyze(
                positions, moves, depth, openingsDirectory,
                [this, progressTextPointer, progressPointer](
                    std::size_t completed, std::size_t total) {
                    QMetaObject::invokeMethod(this,
                        [progressTextPointer, progressPointer, completed, total] {
                            if (progressPointer) {
                                progressPointer->setMaximum(static_cast<int>(total));
                                progressPointer->setValue(static_cast<int>(completed));
                            }
                            if (progressTextPointer) {
                                progressTextPointer->setText(
                                    QStringLiteral("Analyzing move %1 of %2")
                                        .arg(static_cast<qulonglong>(completed))
                                        .arg(static_cast<qulonglong>(total)));
                            }
                        }, Qt::QueuedConnection);
                },
                [&analysisEngine](const Position& position, int requestedDepth) {
                    return analysisEngine.search(position, requestedDepth);
                },
                engineName.toStdString());

            QMetaObject::invokeMethod(this,
                [this, report, positions, dialogPointer, progressTextPointer, progressPointer,
                 openingValuePointer, pliesValuePointer, whiteValuePointer,
                 blackValuePointer, nodesValuePointer, graphPointer,
                 tablePointer, countsPointer, disclaimerPointer] {
                    reviewRunning_ = false;
                    if (reviewButton_) reviewButton_->setEnabled(true);
                    if (!dialogPointer) return;

                    if (progressPointer) {
                        progressPointer->setValue(progressPointer->maximum());
                    }
                    if (progressTextPointer) {
                        progressTextPointer->setText(
                            report.complete ? QStringLiteral("Analysis complete")
                                            : QStringLiteral("Analysis could not be completed"));
                    }

                    if (!report.error.empty()) {
                        if (openingValuePointer) {
                            openingValuePointer->setText(QStringLiteral("Unavailable"));
                        }
                        if (countsPointer) {
                            countsPointer->setText(QString::fromStdString(report.error));
                        }
                        if (disclaimerPointer) disclaimerPointer->clear();
                        return;
                    }

                    std::map<std::string, int> countsByClassification;
                    for (const MoveReview& move : report.moves) {
                        ++countsByClassification[GameReview::classificationName(move.classification)];
                    }

                    QString opening = QStringLiteral("Opening not identified");
                    if (!report.openingName.empty()) {
                        opening = QStringLiteral("%1 · %2")
                            .arg(QString::fromStdString(report.openingEco),
                                 QString::fromStdString(report.openingName));
                    }

                    if (openingValuePointer) openingValuePointer->setText(opening);
                    if (pliesValuePointer) {
                        pliesValuePointer->setText(QString::number(report.moves.size()));
                    }
                    if (whiteValuePointer) {
                        whiteValuePointer->setText(
                            QStringLiteral("%1%").arg(report.whitePrecision, 0, 'f', 1));
                    }
                    if (blackValuePointer) {
                        blackValuePointer->setText(
                            QStringLiteral("%1%").arg(report.blackPrecision, 0, 'f', 1));
                    }
                    if (nodesValuePointer) {
                        nodesValuePointer->setText(
                            QString::number(static_cast<qulonglong>(report.totalNodes)));
                    }

                    QString countText = QStringLiteral("MOVE QUALITY");
                    for (const auto& [name, count] : countsByClassification) {
                        countText += QStringLiteral("     ·     %1  %2")
                            .arg(QString::fromStdString(name))
                            .arg(count);
                    }
                    if (countsPointer) countsPointer->setText(countText);

                    if (graphPointer) {
                        std::vector<double> whiteScores;
                        whiteScores.reserve(report.moves.size() + 1);
                        whiteScores.push_back(0.0);
                        for (const MoveReview& reviewedMove : report.moves) {
                            const double score = static_cast<double>(reviewedMove.playedScoreCp);
                            whiteScores.push_back(reviewedMove.side == mychess::Color::White
                                ? score : -score);
                        }
                        graphPointer->setWhiteScores(std::move(whiteScores));
                    }

                    if (tablePointer) {
                        tablePointer->setRowCount(static_cast<int>(report.moves.size()));
                        for (std::size_t index = 0; index < report.moves.size(); ++index) {
                            const MoveReview& move = report.moves[index];
                            const int row = static_cast<int>(index);
                            const QString moveNumber = QStringLiteral("%1%2")
                                .arg(static_cast<qulonglong>((move.ply + 1) / 2))
                                .arg(move.side == mychess::Color::White
                                         ? QStringLiteral(".") : QStringLiteral("..."));
                            const QString side = move.side == mychess::Color::White
                                ? QStringLiteral("White") : QStringLiteral("Black");
                            const QString evaluation =
                                QStringLiteral("%1  →  %2")
                                    .arg(move.bestScoreCp / 100.0, 0, 'f', 2)
                                    .arg(move.playedScoreCp / 100.0, 0, 'f', 2);

                            const std::array<QString, 8> cells{
                                moveNumber,
                                side,
                                reviewMoveNotation(move, positions[index]),
                                QString::fromLatin1(GameReview::classificationName(move.classification)),
                                QString::fromStdString(move.bestSan),
                                QStringLiteral("%1%").arg(move.expectedPointsLost * 100.0, 0, 'f', 1),
                                evaluation,
                                QString::fromStdString(move.explanation)
                            };

                            for (int column = 0; column < static_cast<int>(cells.size()); ++column) {
                                auto* item = new QTableWidgetItem(cells[static_cast<std::size_t>(column)]);
                                if (column != 7) item->setTextAlignment(Qt::AlignCenter);
                                if (column == 2) {
                                    item->setToolTip(QStringLiteral("Standard algebraic notation: %1")
                                        .arg(QString::fromStdString(move.san)));
                                } else if (column == 3) {
                                    item->setToolTip(
                                        QStringLiteral("%1 move\n%2")
                                            .arg(QString::fromLatin1(
                                                GameReview::classificationName(move.classification)),
                                                QString::fromStdString(move.explanation)));
                                }

                                if (column == 0) {
                                    item->setForeground(QColor("#8291a1"));
                                } else if (column == 1) {
                                    item->setForeground(move.side == mychess::Color::White
                                        ? QColor("#e7dcc9") : QColor("#a9c2dc"));
                                } else if (column == 2) {
                                    QFont font = item->font();
                                    font.setBold(true);
                                    font.setPointSize(font.pointSize() + 1);
                                    item->setFont(font);
                                    item->setForeground(QColor("#f1f5f9"));
                                } else if (column == 3) {
                                    const QColor accent = classificationColor(move.classification);
                                    item->setIcon(classificationIcon(move.classification));
                                    item->setForeground(accent);
                                    item->setBackground(QColor(accent.red(), accent.green(), accent.blue(), 22));
                                    QFont font = item->font();
                                    font.setBold(true);
                                    item->setFont(font);
                                } else if (column == 4) {
                                    item->setForeground(QColor("#a9c6e2"));
                                } else if (column == 5) {
                                    item->setForeground(classificationColor(move.classification));
                                } else if (column == 6) {
                                    item->setForeground(QColor("#aebbc8"));
                                } else {
                                    item->setForeground(QColor("#a5b1be"));
                                }

                                tablePointer->setItem(row, column, item);
                            }
                        }
                        tablePointer->resizeRowsToContents();
                    }

                    QString note = QStringLiteral(
                        "%1 performed this game analysis. IMPERION remains the independent "
                        "engine that plays against you. Expected-points precision is an approximation, "
                        "not Chess.com's proprietary CAPS2 accuracy score.")
                            .arg(QString::fromStdString(report.engineName));
                    if (!report.warning.empty()) {
                        note += QStringLiteral("  ") + QString::fromStdString(report.warning);
                    }
                    if (disclaimerPointer) disclaimerPointer->setText(note);
                }, Qt::QueuedConnection);
        });

    worker->setParent(this);
    QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
    dialog.exec();
}


} // namespace mychess::gui
