#include <QPainter>
#include <QWidget>
#include <QApplication>
#include <QMouseEvent>

class SimpleWidget: public QWidget {
private:
    QRect blockRect = QRect(50, 50, 150, 80);
    QPoint lastMousePos;
    bool isDragging = false;

protected:
    void paintEvent(QPaintEvent *) override { // внутренний слот! 
        QPainter painter(this);
        painter.setBrush(Qt::red);
        painter.drawRect(blockRect);
        painter.setPen(Qt::blue);
        painter.setFont(QFont("Arial", 30));
        painter.drawText(blockRect, Qt::AlignCenter, "Qt");
    }

    void mousePressEvent(QMouseEvent *event) override {
        QPoint mousePos = event->pos();
        if (blockRect.contains(mousePos)) {
            lastMousePos = mousePos;
            isDragging = true;
        }
        
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (!isDragging) { return; }
        QPoint mousePos = event->pos();
        QPoint delta = mousePos - lastMousePos;
        blockRect.translate(delta);
        lastMousePos = mousePos;
        update();
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        isDragging = false;
    }


};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    SimpleWidget *wid = new SimpleWidget(); // ему необязательно жить в куче , можно на стеке 
    wid->show();


    return app.exec();
}