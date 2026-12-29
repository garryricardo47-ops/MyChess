#include "gui/main_window.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName("MyChess");
    QApplication::setOrganizationName("MyChess");

    mychess::gui::MainWindow window;
    window.show();
    return application.exec();
}
