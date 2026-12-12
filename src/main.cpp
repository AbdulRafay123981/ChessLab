#include "chesslab/ui/main_window.hpp"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ChessLab"));
    QCoreApplication::setApplicationName(QStringLiteral("ChessLab"));

    chesslab::ui::MainWindow window;
    window.show();

    return application.exec();
}
