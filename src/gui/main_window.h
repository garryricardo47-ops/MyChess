#pragma once

#include <QMainWindow>

class QLabel;
class QListWidget;
class QComboBox;
class QPushButton;
class QThread;

namespace mychess::gui {

class ChessBoardWidget;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    ChessBoardWidget* board_{nullptr};
    QLabel* statusLabel_{nullptr};
    QLabel* explanationLabel_{nullptr};
    QListWidget* moveList_{nullptr};
    QComboBox* reviewEngine_{nullptr};
    QComboBox* reviewDepth_{nullptr};
    QPushButton* reviewButton_{nullptr};
    bool reviewRunning_{false};

    void startGameReview();
};

} // namespace mychess::gui
