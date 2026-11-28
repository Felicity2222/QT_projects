#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QPointF>
#include <QImage>

class Widget : public QWidget {
    Q_OBJECT
public:
    explicit Widget(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QPointF A {200, 200};
    QPointF B {600, 600};
    QPointF P {400, 220};

    int m_dragIndex = -1;   // 0 — тащится A, 1 — тащится B, 2 — тащится P
    static constexpr double POINT_RADIUS = 20.0;

    // Кэш фона (полуплоскости), чтобы не пересчитывать каждый кадр
    QImage m_bgCache;
    bool   m_bgDirty = true;


    double cross(const QPointF& a, const QPointF& b, const QPointF& p) const;

    // Расстояние от точки P до прямой AB
    double distanceToLine(const QPointF& p) const;


    void rebuildBackground();

    // Цвет полуплоскости для точки
    QColor sideColor(const QPointF& p) const;
};

#endif // WIDGET_H
