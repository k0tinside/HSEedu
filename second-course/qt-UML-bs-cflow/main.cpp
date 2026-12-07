#include <QApplication>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineF>
#include <QPainter>
#include <QPolygonF>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QFileDialog>
#include <QMap>
#include <QMessageBox>
#include <QProcess>

class DiagramEdge;

class DiagramNode : public QGraphicsItem {
public:
    DiagramNode() {
        setFlag(ItemIsMovable);
        setFlag(ItemIsSelectable);
        setFlag(ItemSendsGeometryChanges);
        setZValue(1);
    }

    void addEdge(DiagramEdge *edge) { edges.append(edge); }
    void removeEdge(DiagramEdge *edge) { edges.removeOne(edge); }
    QList<DiagramEdge*> getEdges() const { return edges; }

    QPointF centerInScene() const {
        return mapToScene(boundingRect().center());
    }

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    QList<DiagramEdge*> edges;
};


class DiagramEdge : public QGraphicsItem {
public:
    enum EdgeType { Association, Inheritance };

    DiagramEdge(DiagramNode *from, DiagramNode *to, EdgeType type)
        : from(from), to(to), type(type) {
        setZValue(0);
        from->addEdge(this);
        to->addEdge(this);
        adjust();
    }

    DiagramNode* sourceNode() const { return from; }
    DiagramNode* destNode() const { return to; }

    void adjust() {
        if (!from || !to) return;
        prepareGeometryChange();
        sourcePoint = from->centerInScene();
        destPoint = to->centerInScene();
    }

    QRectF boundingRect() const override {
        return QRectF(sourcePoint, destPoint).normalized().adjusted(-20, -20, 20, 20);
    }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override {
        QLineF line(sourcePoint, destPoint);
        if (line.length() < 1) return;

        painter->setPen(QPen(Qt::black, 2));
        painter->drawLine(line);

        // рисуем наконечник стрелки
        QPointF tip = line.center();
        QLineF wing1(tip, sourcePoint);
        wing1.setLength(14);
        QLineF wing2 = wing1;
        wing1.setAngle(wing1.angle() + 30);
        wing2.setAngle(wing2.angle() - 30);

        if (type == Association) {
            painter->drawLine(wing1);
            painter->drawLine(wing2);
        } else { // Inheritance: пустой белый треугольник
            QPolygonF triangle;
            triangle << tip << wing1.p2() << wing2.p2();
            painter->setBrush(Qt::white);
            painter->drawPolygon(triangle);
        }
    }

private:
    DiagramNode *from;
    DiagramNode *to;
    EdgeType type;
    QPointF sourcePoint;
    QPointF destPoint;
};

inline QVariant DiagramNode::itemChange(GraphicsItemChange change, const QVariant &value) {
    if (change == ItemPositionHasChanged) {
        for (auto edge : edges) {
            edge->adjust();
        }
    }
    return QGraphicsItem::itemChange(change, value);
}

class UmlClassNode : public DiagramNode {
public:
    UmlClassNode(const QString &name,
                 const QString &fields,
                 const QString &methods)
        : className(name), fieldsText(fields), methodsText(methods) {}

    QRectF boundingRect() const override {
        return QRectF(0, 0, width, height);
    }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override {
        QRectF r = boundingRect();

        painter->setBrush(Qt::gray);
        painter->setPen(isSelected() ? QPen(Qt::blue, 2, Qt::DashLine)
                                     : QPen(Qt::black, 1.5));
        painter->drawRect(r);

        // разделительные линии 3 UML-секций
        painter->setPen(QPen(Qt::black, 1));
        painter->drawLine(QPointF(0, 30), QPointF(width, 30));
        painter->drawLine(QPointF(0, 80), QPointF(width, 80));

        // 1. заголовок (имя класса)
        QFont font = painter->font();
        font.setBold(true);
        painter->setFont(font);
        painter->drawText(QRectF(0, 0, width, 30), Qt::AlignCenter, className);

        // 2-3. поля и методы
        font.setBold(false);
        painter->setFont(font);
        painter->drawText(QRectF(0, 30, width, 50).adjusted(6, 4, -6, -4),
                          Qt::AlignLeft | Qt::AlignTop, fieldsText);
        painter->drawText(QRectF(0, 80, width, 50).adjusted(6, 4, -6, -4),
                          Qt::AlignLeft | Qt::AlignTop, methodsText);
    }

protected:
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *) override {
        bool ok;
        QString newName = QInputDialog::getText(
            nullptr, "UML Класс", "Имя класса:", QLineEdit::Normal, className, &ok);
        if (!ok || newName.isEmpty()) return;
        className = newName;

        QString newFields = QInputDialog::getMultiLineText(
            nullptr, "UML Класс", "Поля (по одному в строке):", fieldsText, &ok);
        if (ok) fieldsText = newFields;

        QString newMethods = QInputDialog::getMultiLineText(
            nullptr, "UML Класс", "Методы (по одному в строке):", methodsText, &ok);
        if (ok) methodsText = newMethods;

        update();
    }

private:
    QString className;
    QString fieldsText;
    QString methodsText;
    double width = 180;
    double height = 130;
};


class BlockSchemeNode : public DiagramNode {
public:
    enum ShapeType { Terminator, Process, IOput, Decision };
    // terminator - oval, process - rect, IOput (in/out put) - parallelogram, decision - romb

    BlockSchemeNode(ShapeType shape, const QString &text = "Шаг")
        : shape(shape), text(text) {}

    QRectF boundingRect() const override {
        return QRectF(0, 0, width, height);
    }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override {
        QRectF r = boundingRect();
        painter->setBrush(QColor(220, 240, 255));
        painter->setPen(isSelected() ? QPen(Qt::blue, 2, Qt::DashLine)
                                     : QPen(Qt::black, 1.5));

        if (shape == Process) {
            painter->drawRect(r);
        } else if (shape == Terminator) {
            painter->drawEllipse(r);
        } else if (shape == IOput) {
            double shift = 20;
            QPointF ltPoint(r.left() + shift, r.top());
            QPointF rtPoint(r.right(), r.top());
            QPointF rbPoint(r.right() - shift, r.bottom());
            QPointF lbPoint(r.left(), r.bottom());
            QVector<QPointF> points = {ltPoint, rtPoint, rbPoint, lbPoint};
            QPolygonF para(points);
            painter->drawPolygon(para);
        } else {
            QPointF topPoint(r.center().x(), r.top());
            QPointF rightPoint(r.right(), r.center().y());
            QPointF bottomPoint(r.center().x(), r.bottom());
            QPointF leftPoint(r.left(), r.center().y());
            QVector<QPointF> points = {topPoint, rightPoint, bottomPoint, leftPoint};
            QPolygonF romb(points);
            painter->drawPolygon(romb);
        }

        painter->setPen(Qt::black);
        painter->drawText(r.adjusted(8, 4, -8, -4),
                          Qt::AlignCenter | Qt::TextWordWrap, text);
    }

protected:
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *) override {
        bool ok;
        QString newText = QInputDialog::getText(
            nullptr, "Блок блок-схемы", "Текст: ", QLineEdit::Normal, text, &ok);
        if (!ok || newText.isEmpty()) {
            return;
        } else {
            text = newText;
            update();
        }
    }

private:
    ShapeType shape;
    QString text;
    double width = 150;
    double height = 70;
};


class DiagramScene : public QGraphicsScene {
public:
    DiagramScene(QObject *parent = nullptr) : QGraphicsScene(parent) {}

    void addUmlClass() {
        auto *node = new UmlClassNode("Class", "", "");
        node->setPos(50, 50);
        addItem(node);
    }

    void addBlockSchemeNode(BlockSchemeNode::ShapeType shape, const QString &defaultText) {
        auto *node = new BlockSchemeNode(shape, defaultText);
        node->setPos(50, 50);
        addItem(node);
    }

    void setEdgeMode(bool enabled, DiagramEdge::EdgeType type) {
        edgeMode = enabled;
        currentEdgeType = type;
        edgeStart = nullptr;
    }

void buildFromCflow(const QString &filePath) {
        QProcess proc;
        proc.start("cflow", QStringList() << filePath);

        if (!proc.waitForFinished(5000)) {
            QMessageBox::warning(nullptr, "Ошибка cflow",
                                 "Не удалось запустить cflow (не установлен?)");
            return;
        }

        QString output = QString::fromUtf8(proc.readAllStandardOutput());
        if (output.trimmed().isEmpty()) {
            QString err = QString::fromUtf8(proc.readAllStandardError());
            QMessageBox::warning(nullptr, "Пустой результат",
                                 "cflow ничего не вернул.\n" + err);
            return;
        }

        edgeStart = nullptr;
        clear();

        QMap<int, DiagramNode*> lastAtLevel;
        QMap<int, int> countAtLevel; // для координат X, чтобы не слипались блоки 

        QStringList lines = output.split('\n');
        for (const QString &line : lines) {
            if (line.trimmed().isEmpty()) continue;

            // глубина по количеству пробелов слева (4 пробела = 1 уровень)
            int spaces = 0;
            while (spaces < line.size() && line[spaces] == ' ') {
                spaces++;
            }
            int level = spaces / 4;

            // имя функции (текст до '(')
            QString funcName = line.trimmed().section('(', 0, 0).section(' ', 0, 0);
            if (funcName.isEmpty()) continue;

            // создание блока и расставляем по сетке (сверху вниз по уровням и вправо чтобы не слипались)
            BlockSchemeNode::ShapeType shape = BlockSchemeNode::Process;
            QString lower = funcName.toLower();
            if (level == 0) {
                shape = BlockSchemeNode::Terminator;
            } else if (lower.contains("print") || lower.contains("scan") ||
                    lower.contains("input") || lower.contains("output") ||
                    lower.contains("read")  || lower.contains("write") ||
                    lower == "puts" || lower == "gets") {
                shape = BlockSchemeNode::IOput;
            } else if (lower.startsWith("is") || lower.startsWith("has") ||
                    lower.startsWith("check") || lower.contains("valid") ||
                    lower.contains("compare")) {
                shape = BlockSchemeNode::Decision;
            }
            auto *node = new BlockSchemeNode(shape, funcName);

            int col = countAtLevel[level]++;
            node->setPos(40 + col * 200, 40 + level * 120);
            addItem(node);

            // соединяем стрелкой с родителем с предыдущего уровня
            if (level > 0 && lastAtLevel.contains(level - 1)) {
                addItem(new DiagramEdge(lastAtLevel[level - 1], node, DiagramEdge::Association));
            }

            lastAtLevel[level] = node;
        }
    }

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        if (edgeMode) {
            QGraphicsItem *item = itemAt(event->scenePos(), QTransform());
            DiagramNode *node = dynamic_cast<DiagramNode*>(item);
            if (node == nullptr) {
                edgeStart = nullptr;
            } else {
                if (edgeStart == nullptr) {
                    edgeStart = node;
                } else if (edgeStart != node) {
                    addItem(new DiagramEdge(edgeStart, node, currentEdgeType));
                    edgeStart = nullptr;
                }
            }
            return;
        }
        QGraphicsScene::mousePressEvent(event);
    }

    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Delete) {
            auto itemsCopy = selectedItems();
            for (auto item : itemsCopy) {
                DiagramNode *node = dynamic_cast<DiagramNode*>(item);
                if (!node) continue;
                if (edgeStart == node) edgeStart = nullptr;
                auto edgesCopy = node->getEdges();
                for (auto edge : edgesCopy) {
                    edge->sourceNode()->removeEdge(edge);
                    edge->destNode()->removeEdge(edge);
                    removeItem(edge);
                    delete edge;
                }
                removeItem(node);
                delete node;
            }
        }
        QGraphicsScene::keyPressEvent(event);
    }

private:
    bool edgeMode = false;
    DiagramEdge::EdgeType currentEdgeType = DiagramEdge::Association;
    DiagramNode *edgeStart = nullptr;
};

class MainWindow : public QWidget {
public:
    MainWindow() {
        auto *mainLayout = new QVBoxLayout(this);

        auto *scene = new DiagramScene(this);
        scene->setSceneRect(0, 0, 900, 600);

        auto *view = new QGraphicsView(scene, this);
        view->setRenderHint(QPainter::Antialiasing);
        mainLayout->addWidget(view, 1);

        auto *panel = new QHBoxLayout();
        mainLayout->addLayout(panel);

        panel->addWidget(new QLabel("UML:", this));
        auto *btnClass = new QPushButton("добавить UML блок", this);
        auto *btnAssoc = new QPushButton("Связь: Ассоциация", this);
        auto *btnInh = new QPushButton("Связь: Наследование", this);
        btnAssoc->setCheckable(true);
        btnInh->setCheckable(true);

        panel->addWidget(btnClass);
        panel->addWidget(btnAssoc);
        panel->addWidget(btnInh);

        connect(btnClass, &QPushButton::clicked, scene, &DiagramScene::addUmlClass);

        connect(btnAssoc, &QPushButton::toggled, this, [scene, btnInh](bool checked) {
            if (checked) btnInh->setChecked(false);
            scene->setEdgeMode(checked, DiagramEdge::Association);
        });

        connect(btnInh, &QPushButton::toggled, this, [scene, btnAssoc](bool checked) {
            if (checked) btnAssoc->setChecked(false);
            scene->setEdgeMode(checked, DiagramEdge::Inheritance);
        });

        auto *blockschemeLayout = new QHBoxLayout();
        mainLayout->addLayout(blockschemeLayout);
        blockschemeLayout->addWidget(new QLabel("Блок-схемы:", this));

        auto *btnCflow = new QPushButton("Из кода (cflow)", this);
        blockschemeLayout->addWidget(btnCflow);

        connect(btnCflow, &QPushButton::clicked, this, [this, scene]() {
            QString filePath = QFileDialog::getOpenFileName(
                this, "Выберите файл с кодом", "", "C/C++ Files (*.c *.cpp *.h);;All Files (*)");
            if (filePath.isEmpty()) return;
            scene->buildFromCflow(filePath);
        });

        auto *btnTerm = new QPushButton("добавить терминатор", this);
        auto *btnProc = new QPushButton("добавить процесс", this);
        auto *btnIOp = new QPushButton("добавить ввод/вывод", this);
        auto *btnDes = new QPushButton("добавить условие", this);

        blockschemeLayout->addWidget(btnTerm);
        blockschemeLayout->addWidget(btnProc);
        blockschemeLayout->addWidget(btnIOp);
        blockschemeLayout->addWidget(btnDes);

        connect(btnTerm, &QPushButton::clicked, this, [this, scene]() {
            bool ok;
            QString text = QInputDialog::getText(
                this, "Создание терминатора (блок-схемы)", "Текст блока:", QLineEdit::Normal, "", &ok);
            if (!ok || text.isEmpty()) return;
            scene->addBlockSchemeNode(BlockSchemeNode::Terminator, text);
        });

        connect(btnProc, &QPushButton::clicked, this, [this, scene]() {
            bool ok;
            QString text = QInputDialog::getText(
                this, "Создание процесса (блок-схемы)", "Текст блока:", QLineEdit::Normal, "", &ok);
            if (!ok || text.isEmpty()) return;
            scene->addBlockSchemeNode(BlockSchemeNode::Process, text);
        });

        connect(btnIOp, &QPushButton::clicked, this, [this, scene]() {
            bool ok;
            QString text = QInputDialog::getText(
                this, "Создание ввода/вывода (блок-схемы)", "Текст блока:", QLineEdit::Normal, "", &ok);
            if (!ok || text.isEmpty()) return;
            scene->addBlockSchemeNode(BlockSchemeNode::IOput, text);
        });

        connect(btnDes, &QPushButton::clicked, this, [this, scene]() {
            bool ok;
            QString text = QInputDialog::getText(
                this, "Создание условия (блок-схемы)", "Текст блока:", QLineEdit::Normal, "", &ok);
            if (!ok || text.isEmpty()) return;
            scene->addBlockSchemeNode(BlockSchemeNode::Decision, text);
        });
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.resize(950, 680);
    window.show();
    return app.exec();
}