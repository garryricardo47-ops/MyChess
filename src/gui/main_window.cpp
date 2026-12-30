#include "gui/main_window.h"

#include "gui/chess_board_widget.h"
#include "engine/game_review.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QColor>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFrame>
#include <QCheckBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QPointer>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <array>
#include <filesystem>
#include <map>
#include <vector>

namespace mychess::gui {

using imperion::GameReview;
using imperion::GameReviewReport;
using imperion::MoveClassification;
using imperion::MoveReview;


namespace {

class EvaluationGraphWidget final : public QWidget {
public:
    explicit EvaluationGraphWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(112);
        setMaximumHeight(132);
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
        painter.fillRect(rect(), QColor("#252a33"));

        const QRectF plot = QRectF(rect()).adjusted(42.0, 22.0, -14.0, -19.0);
        painter.setPen(QColor("#8f99a8"));
        painter.drawText(QRectF(8.0, 4.0, width() - 16.0, 16.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("POSITION EVALUATION  ·  WHITE PERSPECTIVE"));
        if (plot.width() <= 0.0 || plot.height() <= 0.0) return;

        constexpr double Limit = 800.0;
        const auto yFor = [&plot](double score) {
            const double bounded = std::clamp(score, -Limit, Limit);
            return plot.center().y() - (bounded / Limit) * (plot.height() / 2.0);
        };

        painter.setPen(QPen(QColor("#46505e"), 1.0, Qt::DashLine));
        for (const double level : {-800.0, -400.0, 0.0, 400.0, 800.0}) {
            const qreal y = yFor(level);
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }
        painter.setPen(QColor("#aab3c0"));
        painter.drawText(QRectF(2.0, plot.top() - 7.0, 35.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("+8"));
        painter.drawText(QRectF(2.0, plot.center().y() - 7.0, 35.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("0"));
        painter.drawText(QRectF(2.0, plot.bottom() - 7.0, 35.0, 14.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("−8"));

        if (scores_.empty()) {
            painter.setPen(QColor("#9da5b2"));
            painter.drawText(plot, Qt::AlignCenter, QStringLiteral("No evaluation data"));
            return;
        }

        QPainterPath path;
        for (std::size_t i = 0; i < scores_.size(); ++i) {
            const qreal x = scores_.size() == 1
                ? plot.center().x()
                : plot.left() + static_cast<qreal>(i) * plot.width() /
                    static_cast<qreal>(scores_.size() - 1);
            const QPointF point(x, yFor(scores_[i]));
            if (i == 0) path.moveTo(point);
            else path.lineTo(point);
        }
        painter.setPen(QPen(QColor("#91c86b"), 2.2, Qt::SolidLine,
                            Qt::RoundCap, Qt::RoundJoin));
        painter.drawPath(path);
    }

private:
    std::vector<double> scores_{0.0};
};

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

    auto* reviewDepthLabel = new QLabel(QStringLiteral("Analysis depth"), panel);
    reviewDepthLabel->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 11px;"));
    reviewDepth_ = new QComboBox(panel);
    reviewDepth_->addItem(QStringLiteral("Depth 2 — quick"), 2);
    reviewDepth_->addItem(QStringLiteral("Depth 3 — standard"), 3);
    reviewDepth_->addItem(QStringLiteral("Depth 4 — deeper"), 4);
    reviewDepth_->setCurrentIndex(1);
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
    const std::filesystem::path openingsDirectory =
        std::filesystem::path(QCoreApplication::applicationDirPath().toStdWString()) /
        "assets" / "openings";

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("IMPERION — Game Review"));
    dialog.setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    dialog.resize(1100, 680);

    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(18, 16, 18, 14);
    layout->setSpacing(10);

    auto* heading = new QLabel(QStringLiteral("IMPERION GAME REVIEW"), &dialog);
    QFont headingFont = heading->font();
    headingFont.setPointSize(17);
    headingFont.setBold(true);
    heading->setFont(headingFont);
    heading->setStyleSheet(QStringLiteral("color: #f3e8d0; letter-spacing: 2px;"));

    auto* progressText = new QLabel(QStringLiteral("Analyzing the game with IMPERION..."), &dialog);
    progressText->setStyleSheet(QStringLiteral("color: #c3cbd6;"));
    auto* progress = new QProgressBar(&dialog);
    progress->setRange(0, static_cast<int>(moves.size()));
    progress->setValue(0);
    progress->setTextVisible(true);
    progress->setStyleSheet(QStringLiteral(
        "QProgressBar { background: #252a33; color: #e8e2d5; border: 1px solid #3b424e;"
        " border-radius: 5px; text-align: center; min-height: 16px; }"
        "QProgressBar::chunk { background: #81b64c; border-radius: 4px; }"));

    auto* summary = new QLabel(QStringLiteral("The report will appear here when analysis finishes."), &dialog);
    summary->setWordWrap(true);
    summary->setStyleSheet(QStringLiteral(
        "color: #e8e2d5; background: #2a302b; border: 1px solid #465343;"
        " border-radius: 8px; padding: 10px;"));

    auto* evaluationGraph = new EvaluationGraphWidget(&dialog);
    auto* table = new QTableWidget(&dialog);
    table->setColumnCount(8);
    table->setHorizontalHeaderLabels({
        QStringLiteral("Move"), QStringLiteral("Side"), QStringLiteral("Played"),
        QStringLiteral("Classification"), QStringLiteral("Best move"),
        QStringLiteral("EP loss"), QStringLiteral("Evaluation"),
        QStringLiteral("IMPERION's explanation")
    });
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    table->setStyleSheet(QStringLiteral(
        "QTableWidget { background: #252a33; alternate-background-color: #2c323d;"
        " color: #e8e2d5; gridline-color: #414957; border: 1px solid #3b424e; }"
        "QHeaderView::section { background: #343a45; color: #dce3ec; padding: 7px;"
        " border: 0; border-bottom: 1px solid #505968; font-weight: 700; }"
        "QTableWidget::item { padding: 5px; }"));

    auto* disclaimer = new QLabel(&dialog);
    disclaimer->setWordWrap(true);
    disclaimer->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 10px;"));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);

    layout->addWidget(heading);
    layout->addWidget(progressText);
    layout->addWidget(progress);
    layout->addWidget(summary);
    layout->addWidget(evaluationGraph);
    layout->addWidget(table, 1);
    layout->addWidget(disclaimer);
    layout->addWidget(buttons);

    QPointer<QDialog> dialogPointer(&dialog);
    QPointer<QLabel> progressTextPointer(progressText);
    QPointer<QProgressBar> progressPointer(progress);
    QPointer<QLabel> summaryPointer(summary);
    QPointer<EvaluationGraphWidget> evaluationGraphPointer(evaluationGraph);
    QPointer<QTableWidget> tablePointer(table);
    QPointer<QLabel> disclaimerPointer(disclaimer);

    reviewRunning_ = true;
    reviewButton_->setEnabled(false);

    QThread* worker = QThread::create(
        [this, positions, moves, depth, openingsDirectory,
         progressTextPointer, progressPointer, dialogPointer,
         summaryPointer, tablePointer, disclaimerPointer] {
            GameReview analyzer;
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
                                    QStringLiteral("Analyzing move %1 of %2...")
                                        .arg(static_cast<qulonglong>(completed))
                                        .arg(static_cast<qulonglong>(total)));
                            }
                        }, Qt::QueuedConnection);
                });

            QMetaObject::invokeMethod(this,
                [this, report, dialogPointer, progressTextPointer, progressPointer,
                 summaryPointer, evaluationGraphPointer, tablePointer, disclaimerPointer] {
                    reviewRunning_ = false;
                    if (reviewButton_) reviewButton_->setEnabled(true);
                    if (!dialogPointer) return;

                    if (progressPointer) {
                        progressPointer->setValue(progressPointer->maximum());
                    }
                    if (progressTextPointer) {
                        progressTextPointer->setText(
                            report.complete ? QStringLiteral("Analysis complete.")
                                            : QStringLiteral("Analysis could not be completed."));
                    }

                    if (!report.error.empty()) {
                        if (summaryPointer) {
                            summaryPointer->setText(QString::fromStdString(report.error));
                        }
                        if (disclaimerPointer) disclaimerPointer->clear();
                        return;
                    }

                    std::map<std::string, int> counts;
                    for (const MoveReview& move : report.moves) {
                        ++counts[GameReview::classificationName(move.classification)];
                    }

                    QString opening = QStringLiteral("Opening not identified");
                    if (!report.openingName.empty()) {
                        opening = QStringLiteral("%1 %2")
                            .arg(QString::fromStdString(report.openingEco),
                                 QString::fromStdString(report.openingName));
                    }

                    QString countText;
                    for (const auto& [name, count] : counts) {
                        if (!countText.isEmpty()) countText += QStringLiteral("   •   ");
                        countText += QStringLiteral("%1: %2")
                            .arg(QString::fromStdString(name)).arg(count);
                    }

                    if (summaryPointer) {
                        summaryPointer->setText(
                            QStringLiteral("%1   |   %2 plies   |   White precision %3%   |   Black precision %4%   |   %5 nodes\n%6")
                                .arg(opening)
                                .arg(static_cast<qulonglong>(report.moves.size()))
                                .arg(report.whitePrecision, 0, 'f', 1)
                                .arg(report.blackPrecision, 0, 'f', 1)
                                .arg(static_cast<qulonglong>(report.totalNodes))
                                .arg(countText));
                    }

                    if (evaluationGraphPointer) {
                        std::vector<double> whiteScores;
                        whiteScores.reserve(report.moves.size() + 1);
                        whiteScores.push_back(0.0);
                        for (const MoveReview& reviewedMove : report.moves) {
                            const double score = static_cast<double>(reviewedMove.playedScoreCp);
                            whiteScores.push_back(reviewedMove.side == mychess::Color::White
                                ? score : -score);
                        }
                        evaluationGraphPointer->setWhiteScores(std::move(whiteScores));
                    }

                    if (tablePointer) {
                        tablePointer->setRowCount(static_cast<int>(report.moves.size()));
                        for (std::size_t index = 0; index < report.moves.size(); ++index) {
                            const MoveReview& move = report.moves[index];
                            const int row = static_cast<int>(index);
                            const QString moveNumber = QStringLiteral("%1%2")
                                .arg(static_cast<qulonglong>((move.ply + 1) / 2))
                                .arg(move.side == Color::White ? QStringLiteral(".")
                                                               : QStringLiteral("..."));
                            const QString side = move.side == Color::White
                                ? QStringLiteral("White") : QStringLiteral("Black");
                            const QString classification =
                                QStringLiteral("%1 %2")
                                    .arg(QString::fromLatin1(
                                        GameReview::classificationSymbol(move.classification)))
                                    .arg(QString::fromLatin1(
                                        GameReview::classificationName(move.classification))).trimmed();
                            const QString evaluation =
                                QStringLiteral("%1 → %2")
                                    .arg(move.bestScoreCp / 100.0, 0, 'f', 2)
                                    .arg(move.playedScoreCp / 100.0, 0, 'f', 2);
                            const std::array<QString, 8> cells{
                                moveNumber,
                                side,
                                QString::fromStdString(move.san),
                                classification,
                                QString::fromStdString(move.bestSan),
                                QStringLiteral("%1%").arg(move.expectedPointsLost * 100.0, 0, 'f', 1),
                                evaluation,
                                QString::fromStdString(move.explanation)
                            };
                            for (int column = 0; column < static_cast<int>(cells.size()); ++column) {
                                auto* item = new QTableWidgetItem(cells[static_cast<std::size_t>(column)]);
                                if (column == 0 || column == 1 || column == 3 ||
                                    column == 4 || column == 5 || column == 6) {
                                    item->setTextAlignment(Qt::AlignCenter);
                                }
                                if (column == 3) {
                                    QColor labelColor(QStringLiteral("#dce3ec"));
                                    switch (move.classification) {
                                    case MoveClassification::Brilliant: labelColor = QColor("#3fc4c8"); break;
                                    case MoveClassification::Great: labelColor = QColor("#93c56c"); break;
                                    case MoveClassification::Tricky: labelColor = QColor("#b99be8"); break;
                                    case MoveClassification::Best: labelColor = QColor("#8ecf80"); break;
                                    case MoveClassification::Excellent: labelColor = QColor("#a8c98d"); break;
                                    case MoveClassification::Good: labelColor = QColor("#c5d0b7"); break;
                                    case MoveClassification::Book: labelColor = QColor("#d5c18a"); break;
                                    case MoveClassification::Inaccuracy: labelColor = QColor("#e4c36d"); break;
                                    case MoveClassification::Mistake: labelColor = QColor("#e99b58"); break;
                                    case MoveClassification::Miss: labelColor = QColor("#e77d64"); break;
                                    case MoveClassification::Blunder: labelColor = QColor("#ef6262"); break;
                                    }
                                    item->setForeground(labelColor);
                                    QFont font = item->font();
                                    font.setBold(true);
                                    item->setFont(font);
                                }
                                tablePointer->setItem(row, column, item);
                            }
                        }
                        tablePointer->resizeColumnsToContents();
                        tablePointer->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
                    }

                    QString note = QStringLiteral(
                        "IMPERION's expected-points estimate is derived from centipawn scores using a documented logistic approximation. "
                        "Chess.com's rating-based conversion and CAPS2 accuracy formula are not fully public, so these figures are not expected "
                        "to match Chess.com exactly. Book labels use the bundled Lichess CC0 opening dataset.");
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
