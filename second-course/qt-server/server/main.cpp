#include <QApplication>
#include "server.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    WindowServer window;
    window.setWindowTitle("TCP Сервер");
    window.show();

    return app.exec();
}