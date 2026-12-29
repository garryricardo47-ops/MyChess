#include "gui/main_window.h"

#include "gui/chess_board_widget.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace mychess::gui {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("MyChess"));
    resize(1120, 760);
    setMinimumSize(900, 650);

    auto* central = new QWidget(this);
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(24);

    board_ = new ChessBoardWidget(central);
    root->addWidget(board_, 1);

    auto* panel = new QWidget(central);
    panel->setFixedWidth(260);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(0, 8, 0, 8);
    panelLayout->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("MYCHESS"), panel);
    QFont titleFont = title->font();
    titleFont.setPointSize(19);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setStyleSheet(QStringLiteral("color: #f3e8d0; letter-spacing: 3px;"));

    auto* subtitle = new QLabel(QStringLiteral("A chess game, built from scratch."), panel);
    subtitle->setStyleSheet(QStringLiteral("color: #9da5b2;"));

    auto* statusCaption = new QLabel(QStringLiteral("GAME STATUS"), panel);
    statusCaption->setStyleSheet(QStringLiteral(
        "color: #929baa; font-size: 10px; font-weight: 700; letter-spacing: 1px;"));
    statusLabel_ = new QLabel(QStringLiteral("White to move"), panel);
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet(QStringLiteral(
        "color: #f3e8d0; background: #343a45; border-radius: 8px; padding: 12px;"));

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
        "QPushButton { background: #d5b982; color: #20242b; border: 0;"
        " border-radius: 8px; font-weight: 700; }"
        "QPushButton:hover { background: #e4ca96; }"
        "QPushButton:pressed { background: #bea16d; }"));
    QObject::connect(newGame, &QPushButton::clicked, board_, [this] {
        board_->resetGame();
    });

    auto* hint = new QLabel(
        QStringLiteral("Select a piece to see its legal moves. Click a highlighted square to move."),
        panel);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color: #9da5b2; font-size: 11px;"));

    panelLayout->addWidget(title);
    panelLayout->addWidget(subtitle);
    panelLayout->addSpacing(12);
    panelLayout->addWidget(statusCaption);
    panelLayout->addWidget(statusLabel_);
    panelLayout->addSpacing(8);
    panelLayout->addWidget(historyCaption);
    panelLayout->addWidget(moveList_, 1);
    panelLayout->addWidget(newGame);
    panelLayout->addWidget(hint);

    root->addWidget(panel);
    setCentralWidget(central);
    setStyleSheet(QStringLiteral("QMainWindow, QWidget { background: #1c1f26; color: #e8e2d5; }"));

    board_->setGameChangedCallback([this](const QStringList& moves, const QString& status) {
        statusLabel_->setText(status);
        moveList_->clear();
        moveList_->addItems(moves);
        if (!moves.isEmpty()) {
            moveList_->scrollToBottom();
        }
    });
}

} // namespace mychess::gui
