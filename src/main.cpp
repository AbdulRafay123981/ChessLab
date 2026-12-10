#include "chesslab/ui/main_window.hpp"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);

    chesslab::ui::MainWindow window;
    window.show();

    return application.exec();
}
