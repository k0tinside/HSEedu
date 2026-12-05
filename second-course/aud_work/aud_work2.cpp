#include <QApplication>
#include <QVBoxLayout>
#include <QPushButton>
#include <QListView>
#include <QStringListModel>
#include <QFileDialog>
#include <QDir>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QWidget window; 
    window.resize(500, 500);

    auto *layout = new QVBoxLayout(&window);
    auto *button = new QPushButton("выбор каталога: ", &window);
    auto *listView = new QListView(&window);

    auto *stringModel = new QStringListModel(&window);
    listView->setModel(stringModel);

    auto updateFiles = [&](const QString &dirPath) {
        QDir dir(dirPath);
        QStringList entries = dir.entryList(QDir::NoDotAndDotDot | QDir::AllEntries);
        stringModel->setStringList(entries);
        window.setWindowTitle("выбранный каталог: " + dirPath);
    };

    updateFiles(QDir::homePath());

    layout->addWidget(button);
    layout->addWidget(listView);

    QObject::connect(button, &QPushButton::clicked, [&]() {
        QString dir = QFileDialog::getExistingDirectory(&window, "выбор папки", QDir::homePath());
        if (!dir.isEmpty()) {
            updateFiles(dir);
        }
    });

    window.show();
    return app.exec();
}