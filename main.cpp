#include <QApplication>
#include <QMessageBox>
#include <QTimer>
#include <QDebug>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    qDebug() << "App started";

    MainWindow *w = new MainWindow();
    w->resize(900, 520);

    // гарантированно показываем окно после старта event loop
    QTimer::singleShot(0, [w]() {
        qDebug() << "Showing window";
        w->show();
        w->raise();
        w->activateWindow();
    });

    return app.exec();
}