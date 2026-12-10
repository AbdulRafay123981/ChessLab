#include <QApplication>
#include <QLabel>
#include <QMainWindow>
#include <Qt>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);

    QMainWindow window;
    window.setWindowTitle("ChessLab");
    window.resize(1100, 760);

    auto* welcomeMessage = new QLabel(
        "ChessLab\n\n"
        "The project foundation is in place.\n"
        "Chess rules, engine integration and match controls "
        "will be added in upcoming milestones."
    );

    welcomeMessage->setAlignment(Qt::AlignCenter);
    welcomeMessage->setWordWrap(true);

    window.setCentralWidget(welcomeMessage);
    window.show();

    return application.exec();
}
