#include "server.h"
#include <QVBoxLayout>
#include <QHostAddress>
#include <QTcpSocket>
#include <QFile>

WindowServer::WindowServer(QWidget *parent) : QWidget(parent) {
    QVBoxLayout *layout = new QVBoxLayout(this);

    logArea = new QPlainTextEdit(this);
    logArea->setReadOnly(true);

    layout->addWidget(logArea);

    tcpServer = new QTcpServer(this);

    connect(tcpServer, &QTcpServer::newConnection, this, &WindowServer::reactOnNewCon);

    if (tcpServer->listen(QHostAddress::Any, 5252)) {
        log("Сервер запущен на порту 5252");
    } else {
        log("Ошибка: " + tcpServer->errorString());
    }

}

void WindowServer::log(const QString &message) {
    logArea->appendPlainText(message);
}


void WindowServer::reactOnNewCon() {
    QTcpSocket *con = tcpServer->nextPendingConnection();
    log("Подключен пользователь " + con->peerAddress().toString());

    QFile::remove("rfile");

    connect(con, &QTcpSocket::readyRead, this, [this, con]() {
        QFile file("rfile");

        QByteArray data = con->readAll();

        if (file.open(QIODevice::WriteOnly | QIODevice::Append)) {
            file.write(data);
            file.close();
            log("Получено байт: " + QString::number(data.size()));
        } 
    });

    connect(con, &QTcpSocket::disconnected, con, [this, con]() {
        log("Отлюкчился пользователь " + con->peerAddress().toString());
        con->deleteLater();
    });
}