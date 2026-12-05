#pragma once

#include <QWidget>
#include <QTcpServer>
#include <QPlainTextEdit>
#include <QPushButton>


class WindowServer : public QWidget {
    Q_OBJECT

public:
    explicit WindowServer(QWidget *parent = nullptr);

    void log(const QString &message);

    void reactOnNewCon();

private:

    QTcpServer *tcpServer = nullptr;
    QPlainTextEdit *logArea = nullptr;
};