#pragma once

#include <QMainWindow>

class QLabel;
class QListWidget;

namespace mychess::gui {

class ChessBoardWidget;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    ChessBoardWidget* board_{nullptr};
    QLabel* statusLabel_{nullptr};
    QLabel* explanationLabel_{nullptr};
    QListWidget* moveList_{nullptr};
};

} // namespace mychess::gui
