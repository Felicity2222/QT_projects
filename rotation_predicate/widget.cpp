#include "widget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QResizeEvent>
#include <cmath>

Widget::Widget(QWidget *parent) : QWidget(parent) {
    setWindowTitle("Предикат поворота");
    resize(800, 600);
    setMouseTracking(true);
}

double Widget::cross(const QPointF& a, const QPointF& b, const QPointF& p) const {
    return (b.x() - a.x()) * (p.y() - a.y()) - (b.y() - a.y()) * (p.x() - a.x());
}

double Widget::distanceToLine(const QPointF& p) const {
    double dx = B.x() - A.x();
    double dy = B.y() - A.y();
    double len = std::hypot(dx, dy);
    if (len < 1e-9)
        return 0.0;
    return std::abs(cross(A, B, p)) / len;
}

QColor Widget::sideColor(const QPointF& p) const {
    if (distanceToLine(p) <= POINT_RADIUS)
        return QColor(200, 200, 200);

    double s = cross(A, B, p);
    if (s > 0)
        return QColor(0, 220, 0);
    return QColor(220, 0, 0);
}

void Widget::rebuildBackground() {
    int w = width();
    int h = height();
    if (w <= 0 || h <= 0) return;

    m_bgCache = QImage(w, h, QImage::Format_ARGB32);

    const QRgb leftColor   = qRgba(0, 200, 0, 60);
    const QRgb rightColor  = qRgba(220, 0, 0, 60);
    const QRgb onLineColor = qRgba(220, 220, 220, 40);

    double dx = B.x() - A.x();
    double dy = B.y() - A.y();

    for (int y = 0; y < h; ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(m_bgCache.scanLine(y));
        double base = dx * (y + 0.5 - A.y()) + dy * A.x();

        for (int x = 0; x < w; ++x) {
            double s = base - dy * (x + 0.5);

            if (std::abs(s) < 1.0)   line[x] = onLineColor;
            else if (s > 0)          line[x] = leftColor;
            else                     line[x] = rightColor;
        }
    }

    m_bgDirty = false;
}

void Widget::resizeEvent(QResizeEvent *) {
    m_bgDirty = true;
}

void Widget::paintEvent(QPaintEvent *) {
    if (m_bgDirty || m_bgCache.size() != size())
        rebuildBackground();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.drawImage(0, 0, m_bgCache);

    painter.setPen(QPen(Qt::black, 3));
    painter.drawLine(A, B);

    auto drawPoint = [&](const QPointF& p, const QColor& color, const QString& label) {
        painter.setBrush(color);
        painter.setPen(QPen(Qt::black, 2));
        painter.drawEllipse(p, POINT_RADIUS, POINT_RADIUS);

        painter.setPen(Qt::black);
        QFont f = painter.font(); f.setBold(true); f.setPointSize(12);
        painter.setFont(f);
        painter.drawText(p + QPointF(12, -12), label);
    };

    drawPoint(A, Qt::blue, "A");
    drawPoint(B, Qt::blue, "B");

    QColor pColor = sideColor(P);
    drawPoint(P, pColor, "P");

    double s = cross(A, B, P);
    double dist = distanceToLine(P);

    QString side;
    QColor sideColor;

    if (dist <= POINT_RADIUS) {
        side = "P касается прямой AB";
        sideColor = Qt::darkGray;
    } else if (s > 0) {
        side = "P СЛЕВА от AB";
        sideColor = QColor(0, 150, 0);
    } else {
        side = "P СПРАВА от AB";
        sideColor = QColor(200, 0, 0);
    }

    QFont f = painter.font(); f.setBold(true); f.setPointSize(14);
    painter.setFont(f);
    painter.setPen(sideColor);
    painter.drawText(20, 30, QString("%1 \ncross = %2 ")
                                 .arg(side)
                                 .arg(s, 0, 'f', 2));
}

void Widget::mousePressEvent(QMouseEvent *event) {
    QPointF pos = event->position();
    auto hit = [&](const QPointF& p) {
        return std::hypot(p.x() - pos.x(), p.y() - pos.y()) <= POINT_RADIUS + 3;
    };
    if (hit(A)) m_dragIndex = 0;
    else if (hit(B)) m_dragIndex = 1;
    else if (hit(P)) m_dragIndex = 2;
    else m_dragIndex = -1;
}

void Widget::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragIndex == -1) return;

    QPointF pos = event->position();
    switch (m_dragIndex) {
    case 0: A = pos; m_bgDirty = true; break;
    case 1: B = pos; m_bgDirty = true; break;
    case 2: P = pos; break;
    }
    update();
}

void Widget::mouseReleaseEvent(QMouseEvent *) {
    m_dragIndex = -1;
}
