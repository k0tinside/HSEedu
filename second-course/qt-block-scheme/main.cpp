    #include <QPainter>
    #include <QWidget>
    #include <QApplication>
    #include <QMouseEvent>
    #include <QPolygon>
    #include <QBoxLayout>
    #include <QPushButton>
    #include <QLineEdit>
    #include <QLineF>
    #include <QInputDialog>
    #include <QKeyEvent>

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

        QString getText() const { return text; }

        void setText(const QString &newText) {
            text = newText;
        }

        QRect getRect() const { return rect; }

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

            // отрисовка направления стрелочки!
            if (line.length() < 1) return;
            painter.drawLine(line);
            QPointF tip = line.center();
            QLineF wing1(tip, from->center());
            wing1.setLength(15);
            QLineF wing2 = wing1;
            wing1.setAngle(wing1.angle() + 30);
            wing2.setAngle(wing2.angle() - 30);
            QVector<QPointF> points = {tip, wing1.p2(), wing2.p2()};
            QPolygonF triangle(points);
            painter.setBrush(Qt::black);
            painter.drawPolygon(triangle);
        };

        bool isConnected(Block *block) {
            return (block == from) || (block == to);
        }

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
        Block *selectedBlock = nullptr;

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
            if (selectedBlock != nullptr) {
                painter.setBrush(Qt::NoBrush);
                painter.setPen(QPen(Qt::blue, 2, Qt::DashLine));
                painter.drawRect(selectedBlock->getRect());
            }
        }

        void mousePressEvent(QMouseEvent *event) override {
            QPoint mousePos = event->pos();
            Block *clickedBlock = nullptr;
            for (auto block: blocks) {
                if (block->contains(mousePos)) {
                    clickedBlock = block; 
                }
            }

            if (clickedBlock == nullptr) {
                selectedBlock = nullptr;
                update();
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
                selectedBlock = clickedBlock;
                lastMousePos = mousePos;
                draggedBlock = clickedBlock;
                update();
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

        void mouseDoubleClickEvent(QMouseEvent *event) override {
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

            bool ok;
            QString newText = QInputDialog::getText(this, "редактирование", "введите текст: ", QLineEdit::Normal, clickedBlock->getText(), &ok);
            if (ok) {
                clickedBlock->setText(newText);
                update();
            }
        }

        void keyPressEvent(QKeyEvent *event) override {
            if (event->key() == Qt::Key_Delete) {
                deleteSelected();
            }
        }

    public:
        Canvas() { setFocusPolicy(Qt::StrongFocus); }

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
            selectedBlock = nullptr;
            update();
        }

        void deleteSelected() {
            if (selectedBlock == nullptr) { return; }
            for (int i = arrows.size() - 1; i >= 0; i--) {
                if (arrows[i]->isConnected(selectedBlock)) {
                    // сначала удаляем физический объект, а потом ссылку на него!
                    delete arrows[i];
                    arrows.removeAt(i);
                }
            }
            blocks.removeOne(selectedBlock);
            delete selectedBlock;
            selectedBlock = nullptr;
            update();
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