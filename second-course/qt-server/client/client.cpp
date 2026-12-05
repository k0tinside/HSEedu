#include "client.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QFile>
#include <QHostAddress>


WindowClient::WindowClient(QWidget *parent) : QWidget(parent) {
    
    QVBoxLayout *layout = new QVBoxLayout(this);

    logArea = new QPlainTextEdit(this);
    logArea->setReadOnly(true);
    layout->addWidget(logArea);
    
    socket = new QTcpSocket(this);

    QPushButton *btn = new QPushButton("выбрать и отправить файл на сервер", this);

    layout->addWidget(btn);

    connect(btn, &QPushButton::clicked, this, &WindowClient::selectFile); // нажатие кнопки и выбор файла

    connect(socket, &QTcpSocket::connected, this, &WindowClient::reactOnNewCon);

    connect(socket, &QTcpSocket::disconnected, this, [this]() {
        log("Отключение от сервера");
    }); 

    connect(socket, &QTcpSocket::errorOccurred, this, [this]() {
        log("Ошибка сети: " + socket->errorString());
    });
}

void WindowClient::log(const QString &message) {
    logArea->appendPlainText(message);
}

void WindowClient::selectFile() {

    filepath = QFileDialog::getOpenFileName(this, "выберите файл для отправки");

    if (filepath.isEmpty()) {
        return;
    }

    log("Выбран файл: " + filepath);
    log("Подключаюсь к серверу...");

    socket->connectToHost(QHostAddress::LocalHost, 5252);
}

void WindowClient::reactOnNewCon() {
    
    log("Подключение к серверу установлено. Отправление файла...");

    QFile file(filepath);

    if (file.open(QIODevice::ReadOnly)) {
        QByteArray data = file.readAll();
        socket->write(data);
        file.close();
        log("Отправлено байт: " + QString::number(data.size()));
    } else {
        log("Не удалось открыть файл");
    }
    socket->disconnectFromHost();

}