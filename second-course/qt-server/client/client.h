#pragma once

#include <QWidget>
#include <QPlainTextEdit>
#include <QTcpSocket>
#include <QString>

class WindowClient : public QWidget {
    Q_OBJECT

public:
    explicit WindowClient(QWidget *parent = nullptr);

    void selectFile();
    void reactOnNewCon();
    void log(const QString &message);

private:

    QPlainTextEdit *logArea = nullptr;
    QTcpSocket *socket = nullptr;
    QString filepath;
};