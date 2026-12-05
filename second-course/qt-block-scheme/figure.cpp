#include <QWidget>
#include <QPainter>

class Block {

public:
    Block(QRect rect, QString text);
    void draw(QPainter &painter) {

    }

    void contains(QPoint point) {

    }

private:
    QRect rect;
    QString text;
};
//  какие вообще класс еще

class Arrow {
public:
    Arrow(Block *from, Block *to);
    void draw(QPainter &painter) {

    }
};


class Rectangle : public Block{
    Rectangle() : Block();

}