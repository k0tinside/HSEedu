#include <QApplication>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLineF>
#include <QPainter>
#include <QPolygonF>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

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
        for (auto edge: edges) {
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

class DiagramScene : public QGraphicsScene {
public:
    DiagramScene(QObject *parent = nullptr) : QGraphicsScene(parent) {}

    void addUmlClass() {
        auto *node = new UmlClassNode("Class", "", "");
        node->setPos(50, 50);
        addItem(node);
    }

    void setEdgeMode(bool enabled, DiagramEdge::EdgeType type) {
        edgeMode = enabled;
        currentEdgeType = type;
        edgeStart = nullptr;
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
            for (auto item: itemsCopy) {
                DiagramNode *node = dynamic_cast<DiagramNode*>(item);
                if (!node) continue;
                if (edgeStart == node) edgeStart = nullptr;
                auto edgesCopy = node->getEdges();
                for (auto edge: edgesCopy) {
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

        auto *btnClass = new QPushButton("добавить UML Класс", this);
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
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.resize(950, 680);
    window.show();
    return app.exec();
}   