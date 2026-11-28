#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QThread>
#include <QtConcurrent>
#include <QFuture>
#include <QRandomGenerator>
#include <QVector>
#include <QPointF>
#include <QDebug>
#include <QElapsedTimer>
#include <QPolygonF>
#include <algorithm>
#include <numeric>
#include <QMutex>

struct Point {
    double x, y;
};

static inline double cross(const Point& O, const Point& A, const Point& B) {
    return (A.x - O.x) * (B.y - O.y) - (A.y - O.y) * (B.x - O.x);
}

static bool comparePoints(const Point& a, const Point& b) {
    return a.x < b.x || (a.x == b.x && a.y < b.y);
}

static QVector<Point> buildHullSequential(QVector<Point> pts) {
    if (pts.size() < 3) return pts;
    std::sort(pts.begin(), pts.end(), comparePoints);

    QVector<Point> hull;

    for (const Point& p : pts) {
        while (hull.size() >= 2 && cross(hull[hull.size() - 2], hull[hull.size() - 1], p) <= 0)
            hull.pop_back();
        hull.push_back(p);
    }

    int lowerSize = hull.size();
    for (int i = pts.size() - 2; i >= 0; --i) {
        while (hull.size() > lowerSize && cross(hull[hull.size() - 2], hull[hull.size() - 1], pts[i]) <= 0)
            hull.pop_back();
        hull.push_back(pts[i]);
    }
    hull.pop_back();
    return hull;
}

static QVector<Point> buildHullParallel(QVector<Point> pts) {
    if (pts.size() < 100) return buildHullSequential(pts);

    int threads = QThread::idealThreadCount();
    int chunkSize = (pts.size() + threads - 1) / threads;

    QVector<QVector<Point>> chunks;
    for (int i = 0; i < pts.size(); i += chunkSize) {
        chunks.append(pts.mid(i, chunkSize));
    }

    QVector<QVector<Point>> localHulls(chunks.size());
    QVector<int> indices(chunks.size());
    std::iota(indices.begin(), indices.end(), 0);

    QtConcurrent::blockingMap(indices, [&](int i) {
        localHulls[i] = buildHullSequential(chunks[i]);
    });

    QVector<Point> allHullPoints;
    for (const auto& h : localHulls) {
        allHullPoints.append(h);
    }

    return buildHullSequential(allHullPoints);
}

class HullWidget : public QWidget {
public:
    HullWidget(QVector<Point> pts, QVector<Point> hull, qint64 time)
        : m_pts(pts), m_hull(hull), m_time(time) {}

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);

        if (m_hull.size() >= 3) {
            QPolygonF poly;
            for (const Point& pt : m_hull) poly << QPointF(pt.x, pt.y);
            p.setBrush(QColor(0, 200, 0, 100));
            p.setPen(QPen(Qt::darkGreen, 2));
            p.drawPolygon(poly);
        }

        p.setPen(Qt::NoPen);
        for (const Point& pt : m_pts) {
            p.setBrush(Qt::red);
            p.drawEllipse(QPointF(pt.x, pt.y), 2, 2);
        }

        p.setPen(Qt::black);
        p.setFont(QFont("Arial", 12, QFont::Bold));
        p.drawText(10, 30, QString("Точек: %1 | Время: %2 мс | Вершин: %3")
                               .arg(m_pts.size()).arg(m_time).arg(m_hull.size()));
    }

private:
    QVector<Point> m_pts;
    QVector<Point> m_hull;
    qint64 m_time;
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    const int N = 500;
    const int W = 1000, H = 800;

    QVector<Point> pts;
    pts.reserve(N);
    for (int i = 0; i < N; ++i) {
        pts.append({ double(QRandomGenerator::global()->bounded(10, W - 10)),
                    double(QRandomGenerator::global()->bounded(10, H - 10)) });
    }

    QElapsedTimer timer;
    timer.start();
    QVector<Point> hull = buildHullParallel(pts);
    qint64 elapsed = timer.elapsed();

    qDebug() << "Многопоточчный Грэхем:" << elapsed << "мс, вершин:" << hull.size();

    HullWidget w(pts, hull, elapsed);
    w.resize(W, H);
    w.setWindowTitle("Многопоточчный Грэхем (500 точек)");
    w.show();

    return app.exec();
}
