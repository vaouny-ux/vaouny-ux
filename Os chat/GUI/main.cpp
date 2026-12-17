#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("OS Chat System"));
    app.setOrganizationName(QStringLiteral("OS Course Project"));

    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}
