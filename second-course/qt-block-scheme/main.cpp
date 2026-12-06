    #include <QPainter>
    #include <QWidget>
    #include <QApplication>
    #include <QMouseEvent>
    #include <QPolygon>
    #include <QBoxLayout>
    #include <QPushButton>
    #include <QLineEdit>
    #include <QLineF>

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
            QLineF line(from->center(), to->center());
            if (line.length() < 1) return;
            painter.drawLine(line);
            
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
        bool arrowMode = false;
        Block *arrowStart = nullptr;

    protected:
        void paintEvent(QPaintEvent *) override {
            QPainter painter(this);
            painter.fillRect(rect(), Qt::white);
            for (auto arrow: arrows) {
                arrow->draw(painter);
            }
            for (auto block: blocks) {
                block->draw(painter);
            }
        }

        void mousePressEvent(QMouseEvent *event) override {
            QPoint mousePos = event->pos();
            Block *clickedBlock = nullptr;
            for (auto block: blocks) {
                if (block->contains(mousePos)) {
                    clickedBlock = block; 
                    break;
                }
            }

            if (clickedBlock == nullptr) {
                return;
            }

            if (arrowMode) {
                if (arrowStart == nullptr) {
                    arrowStart = clickedBlock;
                } else if (arrowStart != clickedBlock) {
                    addArrow(arrowStart, clickedBlock);
                    arrowStart = nullptr;
                }
            } else {
                lastMousePos = mousePos;
                draggedBlock = clickedBlock;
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
        Canvas() {}

        ~Canvas() {
            for (auto block : blocks) {
                delete block;
            }
            for (auto arrow : arrows) {
                delete arrow;
            }
        }

        void addRect(const QString &text) {
            Block *b = new Block(QRect(50, 50, 150, 80), text);
            blocks.append(b);
            update();
        }

        void addOval(const QString &text) {
            Block *b = new Oval(QRect(50, 50, 150, 80), text);
            blocks.append(b);
            update();
        }

        void addRomb(const QString &text) {
            Block *b = new Romb(QRect(50, 50, 150, 80), text);
            blocks.append(b);
            update();
        }

        void addArrow(Block *from, Block *to) {
            Arrow *a = new Arrow(from, to);
            arrows.append(a);
            update();
        }

        void changeMode(bool vkl) {
            arrowStart = nullptr;
            arrowMode = vkl;
        }

    };


    class MainWindow : public QWidget {

    public:
        MainWindow() {
            QVBoxLayout *layoutCanvas = new QVBoxLayout(this);
            Canvas *canvas = new Canvas();
            layoutCanvas->addWidget(canvas, 1);

            QHBoxLayout *layout = new QHBoxLayout();
            layoutCanvas->addLayout(layout);

            QLineEdit *input = new QLineEdit(this);
            input->setPlaceholderText("текст блока: ");
            layout->addWidget(input);

            QPushButton *btnRect = new QPushButton("создать прямоугольник", this);
            layout->addWidget(btnRect);
            connect(btnRect, &QPushButton::clicked, canvas, [input, canvas]() {
                canvas->addRect(input->text());
                input->clear();
            });

            QPushButton *btnOval = new QPushButton("создать овал", this);
            layout->addWidget(btnOval);
            connect(btnOval, &QPushButton::clicked, canvas, [input, canvas]() {
                canvas->addOval(input->text());
                input->clear();
            });

            QPushButton *btnRomb = new QPushButton("создать ромб", this);
            layout->addWidget(btnRomb);
            connect(btnRomb, &QPushButton::clicked, canvas, [input, canvas]() {
                canvas->addRomb(input->text());
                input->clear();
            });

            QPushButton *btnMode = new QPushButton("рисовать стрелки", this);
            btnMode->setCheckable(true);
            layout->addWidget(btnMode);
            connect(btnMode, &QPushButton::toggled, canvas, &Canvas::changeMode);
        }

    private:

    };



    int main(int argc, char *argv[]) {
        QApplication app(argc, argv);

        MainWindow window;
        window.resize(700, 500);
        window.show();

        return app.exec();
    }