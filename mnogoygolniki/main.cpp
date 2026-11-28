#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPolygonF>
#include <QVector>
#include <QButtonGroup>
#include <cmath>
#include <algorithm>

class ConvexPolygonWidget : public QWidget {
public:
    enum Operation { OP_NONE, OP_UNION, OP_INTERSECTION, OP_DIFFERENCE };

    ConvexPolygonWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(900, 650);
        setMouseTracking(true);
        currentOperation = OP_NONE;
        activeTarget = 0;

        QPushButton* btnTarget1 = new QPushButton("Режим: Многоугольник 1");
        QPushButton* btnTarget2 = new QPushButton("Режим: Многоугольник 2");
        btnTarget1->setCheckable(true);
        btnTarget2->setCheckable(true);
        btnTarget1->setChecked(true);

        QButtonGroup* targetGroup = new QButtonGroup(this);
        targetGroup->addButton(btnTarget1, 0);
        targetGroup->addButton(btnTarget2, 1);
        targetGroup->setExclusive(true);

        connect(targetGroup, &QButtonGroup::idClicked, this, [this](int id) {
            activeTarget = id;
        });

        QPushButton* btnUnion = new QPushButton("Объединение");
        QPushButton* btnIntersect = new QPushButton("Пересечение");
        QPushButton* btnDiff = new QPushButton("Разность");
        QPushButton* btnClear = new QPushButton("Очистить всё");

        QHBoxLayout* topLayout = new QHBoxLayout();
        topLayout->addWidget(btnTarget1);
        topLayout->addWidget(btnTarget2);
        topLayout->addSpacing(20);
        topLayout->addWidget(btnUnion);
        topLayout->addWidget(btnIntersect);
        topLayout->addWidget(btnDiff);
        topLayout->addWidget(btnClear);
        topLayout->addStretch();

        QVBoxLayout* mainLayout = new QVBoxLayout(this);
        mainLayout->addLayout(topLayout);
        mainLayout->addStretch();
        setLayout(mainLayout);

        connect(btnUnion, &QPushButton::clicked, [this]() { currentOperation = OP_UNION; update(); });
        connect(btnIntersect, &QPushButton::clicked, [this]() { currentOperation = OP_INTERSECTION; update(); });
        connect(btnDiff, &QPushButton::clicked, [this]() { currentOperation = OP_DIFFERENCE; update(); });
        connect(btnClear, &QPushButton::clicked, [this]() {
            points1.clear();
            points2.clear();
            hull1.clear();
            hull2.clear();
            draggingPoly = -1;
            draggingIndex = -1;
            currentOperation = OP_NONE;
            update();
        });

        color1 = QColor(100, 150, 250, 120);
        color2 = QColor(250, 150, 100, 120);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        if (!hull1.isEmpty()) {
            painter.setPen(QPen(color1.darker(150), 2));
            painter.setBrush(color1);
            painter.drawPolygon(hull1);
        }

        for (int i = 0; i < points1.size(); ++i) {
            painter.setPen(QPen(Qt::black, 1));
            painter.setBrush(i == draggingIndex && draggingPoly == 0 ? QColor(255, 0, 255) : Qt::black);
            int radius = (i == draggingIndex && draggingPoly == 0) ? 7 : 4;
            painter.drawEllipse(points1[i], radius, radius);
        }

        if (!hull2.isEmpty()) {
            painter.setPen(QPen(color2.darker(150), 2));
            painter.setBrush(color2);
            painter.drawPolygon(hull2);
        }

        for (int i = 0; i < points2.size(); ++i) {
            painter.setPen(QPen(Qt::black, 1));
            painter.setBrush(i == draggingIndex && draggingPoly == 1 ? QColor(255, 0, 255) : Qt::black);
            int radius = (i == draggingIndex && draggingPoly == 1) ? 7 : 4;
            painter.drawEllipse(points2[i], radius, radius);
        }

        if (currentOperation != OP_NONE && !hull1.isEmpty() && !hull2.isEmpty()) {
            QPolygonF result;
            if (currentOperation == OP_UNION) result = hull1.united(hull2);
            else if (currentOperation == OP_INTERSECTION) result = hull1.intersected(hull2);
            else if (currentOperation == OP_DIFFERENCE) result = hull1.subtracted(hull2);

            painter.setPen(QPen(QColor(255, 0, 0), 3));
            painter.setBrush(QColor(255, 50, 50, 180));
            painter.drawPolygon(result);
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;

        for (int i = 0; i < points1.size(); ++i) {
            if (QLineF(event->pos(), points1[i]).length() < 10) {
                draggingPoly = 0;
                draggingIndex = i;
                update();
                return;
            }
        }
        for (int i = 0; i < points2.size(); ++i) {
            if (QLineF(event->pos(), points2[i]).length() < 10) {
                draggingPoly = 1;
                draggingIndex = i;
                update();
                return;
            }
        }

        if (activeTarget == 0) {
            points1.append(event->pos());
            hull1 = buildConvexHull(points1);
        } else {
            points2.append(event->pos());
            hull2 = buildConvexHull(points2);
        }

        currentOperation = OP_NONE;
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (draggingPoly != -1 && draggingIndex != -1) {
            if (draggingPoly == 0) {
                points1[draggingIndex] = event->pos();
                hull1 = buildConvexHull(points1);
            } else {
                points2[draggingIndex] = event->pos();
                hull2 = buildConvexHull(points2);
            }
            update();
        }
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            draggingPoly = -1;
            draggingIndex = -1;
            update();
        }
    }

private:
    QVector<QPointF> points1, points2;
    QPolygonF hull1, hull2;
    QColor color1, color2;

    int activeTarget;
    Operation currentOperation;

    int draggingPoly = -1;
    int draggingIndex = -1;

    QPolygonF buildConvexHull(QVector<QPointF> points) {
        if (points.size() < 3) return QPolygonF();

        std::sort(points.begin(), points.end(), [](const QPointF& a, const QPointF& b) {
            return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y());
        });

        auto crossProduct = [](const QPointF& O, const QPointF& A, const QPointF& B) {
            return (A.x() - O.x()) * (B.y() - O.y()) - (A.y() - O.y()) * (B.x() - O.x());
        };

        QVector<QPointF> hull;
        for (const auto& p : points) {
            while (hull.size() >= 2 && crossProduct(hull[hull.size() - 2], hull[hull.size() - 1], p) <= 0) {
                hull.pop_back();
            }
            hull.push_back(p);
        }

        size_t lowerSize = hull.size();
        for (int i = points.size() - 2; i >= 0; --i) {
            while (hull.size() > lowerSize && crossProduct(hull[hull.size() - 2], hull[hull.size() - 1], points[i]) <= 0) {
                hull.pop_back();
            }
            hull.push_back(points[i]);
        }

        hull.pop_back();
        return QPolygonF(hull);
    }
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    ConvexPolygonWidget w;
    w.setWindowTitle("Выпуклые многоугольники: Объединение, Пересечение, Разность");
    w.show();
    return a.exec();
}
