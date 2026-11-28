#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QVector>
#include <QPointF>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTabWidget>
#include <QComboBox>
#include <QLabel>
#include <QCheckBox>
#include <cmath>
#include <algorithm>

struct Triangle {
    int a, b, c;
    QPointF center;
    double radiusSq;
};

class DelaunayCanvas : public QWidget {
public:
    DelaunayCanvas(QWidget* parent = nullptr) : QWidget(parent) {
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        setMinimumSize(600, 500);
    }

    void clearAll() {
        points.clear();
        triangles.clear();
        draggingIndex = -1;
        hoveredIndex = -1;
        update();
    }

    void buildTriangulation() {
        computeDelaunay();
        update();
    }

    void setPoints(const QVector<QPointF>& newPoints, bool autoTriangulate = true) {
        points = newPoints;
        if (autoTriangulate) {
            computeDelaunay();
        } else {
            triangles.clear();
        }
        update();
    }

    void setShowCircles(bool show) {
        showCircles = show;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        painter.fillRect(rect(), QColor(245, 245, 250));

        if (showCircles) {
            painter.setPen(QPen(QColor(200, 200, 210), 1, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            for (const auto& tri : triangles) {
                double r = std::sqrt(tri.radiusSq);
                if (r < 5000) {
                    painter.drawEllipse(tri.center, r, r);
                }
            }
        }

        painter.setPen(QPen(QColor(80, 0, 120), 1.5));

        for (const auto& tri : triangles) {
            int hash = tri.a * 73856093 ^ tri.b * 19349663 ^ tri.c * 83492791;
            int hue = 270 + (hash % 40) - 20;
            int saturation = 150 + (hash % 105);
            int value = 200 + (hash % 55);

            QColor fillColor = QColor::fromHsv(hue, saturation, value, 100);
            painter.setBrush(fillColor);

            QPolygonF poly;
            poly << points[tri.a] << points[tri.b] << points[tri.c];
            painter.drawPolygon(poly);
        }

        for (int i = 0; i < points.size(); ++i) {
            if (i == draggingIndex) {
                painter.setPen(QPen(Qt::white, 2));
                painter.setBrush(QColor(255, 0, 255));
                painter.drawEllipse(points[i], 8, 8);
            } else if (i == hoveredIndex) {
                painter.setPen(QPen(QColor(255, 0, 255), 2));
                painter.setBrush(Qt::white);
                painter.drawEllipse(points[i], 6, 6);
            } else {
                painter.setPen(QPen(QColor(50, 150, 150), 2));
                painter.setBrush(Qt::white);
                painter.drawEllipse(points[i], 5, 5);
            }
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            for (int i = 0; i < points.size(); ++i) {
                if (QLineF(event->pos(), points[i]).length() < 12) {
                    draggingIndex = i;
                    update();
                    return;
                }
            }
            points.append(event->pos());
            if (!triangles.isEmpty()) {
                computeDelaunay();
            }
            update();
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (draggingIndex != -1) {
            points[draggingIndex] = event->pos();
            if (!triangles.isEmpty()) {
                computeDelaunay();
            }
            update();
        } else {
            int newHovered = -1;
            for (int i = 0; i < points.size(); ++i) {
                if (QLineF(event->pos(), points[i]).length() < 12) {
                    newHovered = i;
                    break;
                }
            }
            if (newHovered != hoveredIndex) {
                hoveredIndex = newHovered;
                update();
            }
        }
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            draggingIndex = -1;
            update();
        }
    }

private:
    QVector<QPointF> points;
    QVector<Triangle> triangles;
    int draggingIndex = -1;
    int hoveredIndex = -1;
    bool showCircles = true;

    bool isInCircumcircle(const QPointF& a, const QPointF& b, const QPointF& c, const QPointF& d) {
        double ax = a.x() - d.x(), ay = a.y() - d.y();
        double bx = b.x() - d.x(), by = b.y() - d.y();
        double cx = c.x() - d.x(), cy = c.y() - d.y();

        double det = (ax * ax + ay * ay) * (bx * cy - cx * by) -
                     (bx * bx + by * by) * (ax * cy - cx * ay) +
                     (cx * cx + cy * cy) * (ax * by - bx * ay);

        double orient = (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
        return orient > 0 ? det > 0 : det < 0;
    }

    void calculateCircle(Triangle& t) {
        QPointF A = points[t.a];
        QPointF B = points[t.b];
        QPointF C = points[t.c];

        double D = 2 * (A.x() * (B.y() - C.y()) + B.x() * (C.y() - A.y()) + C.x() * (A.y() - B.y()));
        if (std::abs(D) < 1e-6) {
            t.center = QPointF(0, 0);
            t.radiusSq = 1e18;
            return;
        }

        double Ux = ((A.x()*A.x() + A.y()*A.y()) * (B.y() - C.y()) +
                     (B.x()*B.x() + B.y()*B.y()) * (C.y() - A.y()) +
                     (C.x()*C.x() + C.y()*C.y()) * (A.y() - B.y())) / D;

        double Uy = ((A.x()*A.x() + A.y()*A.y()) * (C.x() - B.x()) +
                     (B.x()*B.x() + B.y()*B.y()) * (A.x() - C.x()) +
                     (C.x()*C.x() + C.y()*C.y()) * (B.x() - A.x())) / D;

        t.center = QPointF(Ux, Uy);
        t.radiusSq = (A.x() - Ux) * (A.x() - Ux) + (A.y() - Uy) * (A.y() - Uy);
    }

    void computeDelaunay() {
        triangles.clear();
        int n = points.size();
        if (n < 3) return;

        for (int i = 0; i < n - 2; ++i) {
            for (int j = i + 1; j < n - 1; ++j) {
                for (int k = j + 1; k < n; ++k) {
                    double area = (points[j].x() - points[i].x()) * (points[k].y() - points[i].y()) -
                                  (points[j].y() - points[i].y()) * (points[k].x() - points[i].x());
                    if (std::abs(area) < 1e-6) continue;

                    bool valid = true;
                    for (int m = 0; m < n; ++m) {
                        if (m == i || m == j || m == k) continue;
                        if (isInCircumcircle(points[i], points[j], points[k], points[m])) {
                            valid = false;
                            break;
                        }
                    }

                    if (valid) {
                        Triangle t;
                        t.a = i; t.b = j; t.c = k;
                        calculateCircle(t);
                        triangles.append(t);
                    }
                }
            }
        }
    }
};

class MainWindow : public QWidget {
public:
    MainWindow(QWidget* parent = nullptr) : QWidget(parent) {
        setWindowTitle("Триангуляция Делоне");
        resize(850, 650);

        QTabWidget* tabWidget = new QTabWidget(this);

        QWidget* tab1 = new QWidget();
        QVBoxLayout* layout1 = new QVBoxLayout(tab1);

        QHBoxLayout* controls1 = new QHBoxLayout();
        QPushButton* btnTriangulate = new QPushButton("Триангуляция");
        QPushButton* btnClear = new QPushButton("Очистить");
        QCheckBox* chkCircles1 = new QCheckBox("Показать окружности");
        chkCircles1->setChecked(true);

        controls1->addWidget(btnTriangulate);
        controls1->addWidget(btnClear);
        controls1->addWidget(chkCircles1);
        controls1->addStretch();

        DelaunayCanvas* canvas1 = new DelaunayCanvas();

        layout1->addLayout(controls1);
        layout1->addWidget(canvas1);

        connect(btnTriangulate, &QPushButton::clicked, canvas1, &DelaunayCanvas::buildTriangulation);
        connect(btnClear, &QPushButton::clicked, canvas1, &DelaunayCanvas::clearAll);
        connect(chkCircles1, &QCheckBox::toggled, canvas1, &DelaunayCanvas::setShowCircles);

        QWidget* tab2 = new QWidget();
        QVBoxLayout* layout2 = new QVBoxLayout(tab2);

        QHBoxLayout* controls2 = new QHBoxLayout();
        QLabel* lblExample = new QLabel("Выберите пример:");
        QComboBox* comboExamples = new QComboBox();
        comboExamples->addItem("Треугольник");
        comboExamples->addItem("Сложный многоугольник (Звезда)");
        comboExamples->addItem("Случайные точки");
        comboExamples->addItem("Окружность");

        QCheckBox* chkCircles2 = new QCheckBox("Показать окружности");
        chkCircles2->setChecked(true);

        controls2->addWidget(lblExample);
        controls2->addWidget(comboExamples);
        controls2->addWidget(chkCircles2);
        controls2->addStretch();

        DelaunayCanvas* canvas2 = new DelaunayCanvas();

        layout2->addLayout(controls2);
        layout2->addWidget(canvas2);

        connect(chkCircles2, &QCheckBox::toggled, canvas2, &DelaunayCanvas::setShowCircles);

        auto loadExample = [canvas2](int index) {
            QVector<QPointF> pts;
            if (index == 0) {
                pts << QPointF(300, 100) << QPointF(150, 400) << QPointF(450, 400);
            } else if (index == 1) {
                int numPoints = 10;
                double outerRadius = 200;
                double innerRadius = 80;
                for (int i = 0; i < numPoints * 2; ++i) {
                    double angle = M_PI * i / numPoints - M_PI / 2;
                    double r = (i % 2 == 0) ? outerRadius : innerRadius;
                    pts << QPointF(300 + r * std::cos(angle), 250 + r * std::sin(angle));
                }
            } else if (index == 2) {
                for (int i = 0; i < 25; ++i) {
                    pts << QPointF(50 + rand() % 500, 50 + rand() % 400);
                }
            } else if (index == 3) {
                int n = 15;
                for (int i = 0; i < n; ++i) {
                    double angle = 2.0 * M_PI * i / n;
                    pts << QPointF(300 + 150 * std::cos(angle), 250 + 150 * std::sin(angle));
                }
                pts << QPointF(300, 250);
            }
            canvas2->setPoints(pts, true);
        };

        connect(comboExamples, QOverload<int>::of(&QComboBox::currentIndexChanged), loadExample);

        loadExample(0);

        tabWidget->addTab(tab1, "Свободное рисование");
        tabWidget->addTab(tab2, "Примеры");

        QVBoxLayout* mainLayout = new QVBoxLayout(this);
        mainLayout->addWidget(tabWidget);
        setLayout(mainLayout);
    }
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    MainWindow window;
    window.show();
    return a.exec();
}
