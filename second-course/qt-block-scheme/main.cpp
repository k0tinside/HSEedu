#include <QPainter>
#include <QWidget>
#include <QApplication>
#include <QMouseEvent>
#include <QPolygon>

class Block { 
public:
    Block(const QRect &rect, const QString &text) : rect(rect), text(text) {}
    virtual ~Block() = default; 
    
    virtual void draw(QPainter &painter){
        painter.setBrush(Qt::gray);
        painter.setPen(Qt::black);
        painter.drawRect(rect);
        painter.setPen(Qt::blue);
        painter.setFont(QFont("Arial", 12));
        painter.drawText(rect, Qt::AlignCenter, text);
    }

    bool contains(QPoint pos) {
        return rect.contains(pos);
    }

    void translate(QPoint delta) {
        rect.translate(delta);
    }

    QPoint center() const { return rect.center(); }

protected:
    QRect rect;
    QString text;
};


class Oval : public Block {
public:
    Oval(const QRect &rect, const QString &text) : Block(rect, text) {}

    void draw(QPainter &painter) override {
        painter.setBrush(Qt::gray);
        painter.setPen(Qt::black);
        painter.drawEllipse(rect);
        painter.setPen(Qt::blue);
        painter.setFont(QFont("Arial", 12));
        painter.drawText(rect, Qt::AlignCenter, text);
    }
};

class Romb : public Block {
public:
    Romb(const QRect &rect, const QString &text) : Block(rect, text) {}

    void draw(QPainter &painter) override {
        painter.setBrush(Qt::gray);
        painter.setPen(Qt::black);  
        QPoint topPoint(rect.center().x(), rect.top());
        QPoint rightPoint(rect.right(), rect.center().y());
        QPoint bottomPoint(rect.center().x(), rect.bottom());
        QPoint leftPoint(rect.left(), rect.center().y());
        QVector<QPoint> points = {topPoint, rightPoint, bottomPoint, leftPoint};
        QPolygon pol(points);
        painter.drawPolygon(pol);
        painter.setPen(Qt::blue);
        painter.setFont(QFont("Arial", 12));
        painter.drawText(rect, Qt::AlignCenter, text);
    }
};


class Arrow {
public:
    Arrow(Block *from, Block *to) : from(from), to(to) {};

    void draw(QPainter &painter) {
        painter.setPen(Qt::black);
        painter.drawLine(from->center(), to->center());
    };

private:
    Block *from;
    Block *to;
};



class Canvas: public QWidget {
private:
    QList<Block*> blocks;
    QList<Arrow*> arrows;
    Block *draggedBlock = nullptr;
    QPoint lastMousePos;

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        for (auto arrow: arrows) {
            arrow->draw(painter);
        }
        for (auto block: blocks) {
            block->draw(painter);
        }

    }

    void mousePressEvent(QMouseEvent *event) override {
        QPoint mousePos = event->pos();
        for (auto block: blocks) {
            if (block->contains(mousePos)) {
                lastMousePos = mousePos;
                draggedBlock = block;
            }
        }        
    }

    void mouseMoveEvent(QMouseEvent *event) override { 
        if (draggedBlock == nullptr) { return; }
        QPoint mousePos = event->pos();
        QPoint delta = mousePos - lastMousePos;
        draggedBlock->translate(delta);
        lastMousePos = mousePos;
        update();
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        draggedBlock = nullptr;
    }

public:
    Canvas() {
        Block *b1 = new Block(QRect(50, 50, 150, 80), "Начало");
        Block *b2 = new Oval(QRect(100, 100, 150, 80), "второй блок");
        Block *b3 = new Romb(QRect(200, 250, 150, 80), "конец");
        blocks.append(b1);
        blocks.append(b2);
        blocks.append(b3);

        Arrow *a1 = new Arrow(b1, b2);
        Arrow *a2 = new Arrow(b2, b3);
        arrows.append(a1);
        arrows.append(a2);
    }

    ~Canvas() {
        for (auto block : blocks) {
            delete block;
        }
        for (auto arrow : arrows) {
            delete arrow;
        }
    }

};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    Canvas canvas;
    canvas.show();

    return app.exec();
}