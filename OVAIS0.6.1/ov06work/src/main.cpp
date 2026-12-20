#include "mainwindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("OnciVision AI Studio");
    app.setOrganizationName("OnciVision");
    app.setFont(QFont("Segoe UI", 10));

    MainWindow window;
    window.show();
    return app.exec();
}
