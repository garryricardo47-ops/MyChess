#include "gui/main_window.h"

#include "gui/chess_board_widget.h"

#include <QFont>
#include <QFrame>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace mychess::gui {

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
    panel->setFixedWidth(290);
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

} // namespace mychess::gui
