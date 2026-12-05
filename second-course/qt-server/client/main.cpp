#include <QApplication>
#include "client.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    WindowClient window;
    window.setWindowTitle("TCP Клиент");
    window.show();

    return app.exec();
}