#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QImage>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QtConcurrent>
#include <QTimer>
#include <cmath>
#include <vector>
#include <algorithm>
#include <limits>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


struct Vec3 {
    double x, y, z;
    Vec3(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
    Vec3 operator*(double s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator*(const Vec3& v) const { return Vec3(x * v.x, y * v.y, z * v.z); }
    Vec3 operator/(double s) const { return Vec3(x / s, y / s, z / s); }
    Vec3 operator-() const { return Vec3(-x, -y, -z); }

    double dot(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 cross(const Vec3& v) const {
        return Vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }
    double length() const { return std::sqrt(x * x + y * y + z * z); }
    Vec3 normalize() const {
        double l = length();
        return l > 1e-8 ? (*this) / l : Vec3(0, 0, 0);
    }
};

struct Ray {
    Vec3 origin;
    Vec3 dir;
};

enum MaterialType {
    MAT_SOLID,
    MAT_BRICK,
    MAT_GRASS,
    MAT_GLASS,
    MAT_EMISSIVE,
    MAT_TREE,
    MAT_WATER
};

struct HitInfo {
    bool hit = false;
    double t = std::numeric_limits<double>::max();
    Vec3 point;
    Vec3 normal;
    Vec3 color;
    MaterialType mat = MAT_SOLID;
    bool castShadow = true;
};


HitInfo intersectBox(const Ray& ray, const Vec3& bmin, const Vec3& bmax, const Vec3& color, MaterialType mat = MAT_SOLID, bool castShadow = true) {
    HitInfo info;
    double tmin = -std::numeric_limits<double>::max();
    double tmax = std::numeric_limits<double>::max();

    for (int i = 0; i < 3; ++i) {
        double orig = (i == 0) ? ray.origin.x : (i == 1 ? ray.origin.y : ray.origin.z);
        double dir  = (i == 0) ? ray.dir.x    : (i == 1 ? ray.dir.y    : ray.dir.z);
        double minB = (i == 0) ? bmin.x       : (i == 1 ? bmin.y       : bmin.z);
        double maxB = (i == 0) ? bmax.x       : (i == 1 ? bmax.y       : bmax.z);

        if (std::abs(dir) < 1e-8) {
            if (orig < minB || orig > maxB) return info;
        } else {
            double t1 = (minB - orig) / dir;
            double t2 = (maxB - orig) / dir;
            if (t1 > t2) std::swap(t1, t2);
            tmin = std::max(tmin, t1);
            tmax = std::min(tmax, t2);
            if (tmin > tmax) return info;
        }
    }

    if (tmin > 1e-4) {
        info.hit = true;
        info.t = tmin;
        info.point = ray.origin + ray.dir * tmin;
        info.color = color;
        info.mat = mat;
        info.castShadow = castShadow;

        const double eps = 1e-4;
        if (std::abs(info.point.x - bmin.x) < eps) info.normal = Vec3(-1, 0, 0);
        else if (std::abs(info.point.x - bmax.x) < eps) info.normal = Vec3(1, 0, 0);
        else if (std::abs(info.point.y - bmin.y) < eps) info.normal = Vec3(0, -1, 0);
        else if (std::abs(info.point.y - bmax.y) < eps) info.normal = Vec3(0, 1, 0);
        else if (std::abs(info.point.z - bmin.z) < eps) info.normal = Vec3(0, 0, -1);
        else info.normal = Vec3(0, 0, 1);
    }
    return info;
}

HitInfo intersectSphere(const Ray& ray, const Vec3& center, double radius, const Vec3& color, MaterialType mat = MAT_SOLID, bool castShadow = true) {
    HitInfo info;
    Vec3 oc = ray.origin - center;
    double b = oc.dot(ray.dir);
    double c = oc.dot(oc) - radius * radius;
    double disc = b * b - c;

    if (disc > 0) {
        double t = -b - std::sqrt(disc);
        if (t > 1e-4) {
            info.hit = true;
            info.t = t;
            info.point = ray.origin + ray.dir * t;
            info.normal = (info.point - center).normalize();
            info.color = color;
            info.mat = mat;
            info.castShadow = castShadow;
        }
    }
    return info;
}

HitInfo intersectCone(const Ray& ray, const Vec3& baseCenter, double radius, double height, const Vec3& color, MaterialType mat = MAT_SOLID) {
    HitInfo info;
    Vec3 apex = baseCenter + Vec3(0, height, 0);

    Vec3 oc = ray.origin - apex;
    double k = radius / height;

    double a = ray.dir.x * ray.dir.x + ray.dir.z * ray.dir.z - k * k * ray.dir.y * ray.dir.y;
    double b = 2.0 * (oc.x * ray.dir.x + oc.z * ray.dir.z - k * k * oc.y * ray.dir.y);
    double c = oc.x * oc.x + oc.z * oc.z - k * k * oc.y * oc.y;

    double disc = b * b - 4 * a * c;
    if (disc > 0 && std::abs(a) > 1e-8) {
        double t1 = (-b - std::sqrt(disc)) / (2 * a);
        double t2 = (-b + std::sqrt(disc)) / (2 * a);

        auto check = [&](double t) {
            if (t > 1e-4 && t < info.t) {
                Vec3 p = ray.origin + ray.dir * t;
                if (p.y >= baseCenter.y && p.y <= apex.y) {
                    info.hit = true;
                    info.t = t;
                    info.point = p;
                    Vec3 n = Vec3(p.x - baseCenter.x, radius, p.z - baseCenter.z).normalize();
                    info.normal = (n.dot(ray.dir) > 0) ? n * -1.0 : n;
                    info.color = color;
                    info.mat = mat;
                }
            }
        };
        check(t1);
        check(t2);
    }

    if (std::abs(ray.dir.y) > 1e-8) {
        double t = (baseCenter.y - ray.origin.y) / ray.dir.y;
        if (t > 1e-4 && t < info.t) {
            Vec3 p = ray.origin + ray.dir * t;
            double dist = std::sqrt((p.x - baseCenter.x) * (p.x - baseCenter.x) + (p.z - baseCenter.z) * (p.z - baseCenter.z));
            if (dist <= radius) {
                info.hit = true;
                info.t = t;
                info.point = p;
                info.normal = Vec3(0, -1, 0);
                info.color = color;
                info.mat = mat;
            }
        }
    }

    return info;
}

HitInfo intersectTriangle(const Ray& ray, const Vec3& v0, const Vec3& v1, const Vec3& v2, const Vec3& color) {
    HitInfo info;
    Vec3 e1 = v1 - v0;
    Vec3 e2 = v2 - v0;
    Vec3 h = ray.dir.cross(e2);
    double a = e1.dot(h);
    if (std::abs(a) < 1e-8) return info;

    double f = 1.0 / a;
    Vec3 s = ray.origin - v0;
    double u = f * s.dot(h);
    if (u < 0.0 || u > 1.0) return info;

    Vec3 q = s.cross(e1);
    double v = f * ray.dir.dot(q);
    if (v < 0.0 || u + v > 1.0) return info;

    double t = f * e2.dot(q);
    if (t > 1e-4) {
        info.hit = true;
        info.t = t;
        info.point = ray.origin + ray.dir * t;
        info.normal = e1.cross(e2).normalize();
        if (info.normal.dot(ray.dir) > 0) info.normal = info.normal * -1.0;
        info.color = color;
        info.mat = MAT_SOLID;
    }
    return info;
}

HitInfo intersectQuad(const Ray& ray, const Vec3& v0, const Vec3& v1, const Vec3& v2, const Vec3& v3, const Vec3& color) {
    HitInfo h1 = intersectTriangle(ray, v0, v1, v2, color);
    if (h1.hit) return h1;
    return intersectTriangle(ray, v0, v2, v3, color);
}

HitInfo intersectPrismRoof(const Ray& ray, double minX, double maxX, double minZ, double maxZ, double baseY, double topY, const Vec3& color) {
    HitInfo best;
    double midX = (minX + maxX) * 0.5;

    Vec3 fl(minX, baseY, maxZ);
    Vec3 fr(maxX, baseY, maxZ);
    Vec3 ft(midX, topY,  maxZ);

    Vec3 bl(minX, baseY, minZ);
    Vec3 br(maxX, baseY, minZ);
    Vec3 bt(midX, topY,  minZ);

    auto check = [&](const HitInfo& h) {
        if (h.hit && h.t < best.t) best = h;
    };

    check(intersectTriangle(ray, fl, fr, ft, color));
    check(intersectTriangle(ray, br, bl, bt, color));
    check(intersectQuad(ray, fl, ft, bt, bl, color));
    check(intersectQuad(ray, fr, br, bt, ft, color));
    check(intersectQuad(ray, bl, br, fr, fl, color));

    return best;
}

HitInfo intersectTaperedBox(const Ray& ray, const Vec3& centerBottom, double wBot, double wTop, double height, const Vec3& color) {
    HitInfo best;
    double hb = wBot * 0.5;
    double ht = wTop * 0.5;
    double y0 = centerBottom.y;
    double y1 = centerBottom.y + height;
    double cx = centerBottom.x;
    double cz = centerBottom.z;

    Vec3 b0(cx - hb, y0, cz + hb), b1(cx + hb, y0, cz + hb), b2(cx + hb, y0, cz - hb), b3(cx - hb, y0, cz - hb);
    Vec3 t0(cx - ht, y1, cz + ht), t1(cx + ht, y1, cz + ht), t2(cx + ht, y1, cz - ht), t3(cx - ht, y1, cz - ht);

    auto check = [&](const HitInfo& h) {
        if (h.hit && h.t < best.t) best = h;
    };

    check(intersectQuad(ray, b0, b1, t1, t0, color));
    check(intersectQuad(ray, b1, b2, t2, t1, color));
    check(intersectQuad(ray, b2, b3, t3, t2, color));
    check(intersectQuad(ray, b3, b0, t0, t3, color));
    check(intersectQuad(ray, t0, t1, t2, t3, color));
    check(intersectQuad(ray, b3, b2, b1, b0, color));

    return best;
}

HitInfo intersectWater(const Ray& ray, const Vec3& center, double radius) {
    HitInfo info;
    double waterY = 0.05;

    if (std::abs(ray.dir.y) > 1e-6) {
        double t = (waterY - ray.origin.y) / ray.dir.y;
        if (t > 1e-4) {
            Vec3 p = ray.origin + ray.dir * t;
            double dx = p.x - center.x;
            double dz = p.z - center.z;
            if (dx * dx + dz * dz <= radius * radius) {
                info.hit = true;
                info.t = t;
                info.point = p;
                info.normal = Vec3(0, 1, 0);
                info.color = Vec3(0.1, 0.3, 0.5);
                info.mat = MAT_WATER;
            }
        }
    }
    return info;
}


Vec3 getBrickColor(const Vec3& p, const Vec3& n) {
    double u = (std::abs(n.z) > 0.5) ? p.x : p.z;
    double v = p.y;

    double brickH = 0.22;
    double brickW = 0.45;
    double mortar = 0.025;

    int row = static_cast<int>(std::floor(v / brickH));
    double offset = (row % 2 != 0) ? (brickW * 0.5) : 0.0;

    double localV = v - row * brickH;
    double shiftedU = u + offset;
    int col = static_cast<int>(std::floor(shiftedU / brickW));
    double localU = shiftedU - col * brickW;

    if (localV < mortar || localU < mortar) {
        return Vec3(0.75, 0.73, 0.70);
    }

    double hash = std::sin(row * 12.9898 + col * 78.233) * 43758.5453;
    double variation = (hash - std::floor(hash)) * 0.12 - 0.06;

    return Vec3(
        std::clamp(0.68 + variation, 0.0, 1.0),
        std::clamp(0.24 + variation * 0.5, 0.0, 1.0),
        std::clamp(0.18 + variation * 0.5, 0.0, 1.0)
        );
}

Vec3 getGrassColor() {
    return Vec3(0.16, 0.48, 0.14);
}


class SceneWidget : public QWidget {
public:
    SceneWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setWindowTitle("Qt Ray Tracing");
        resize(960, 640);
        setFocusPolicy(Qt::StrongFocus);

        renderTimer = new QTimer(this);
        renderTimer->setSingleShot(true);
        connect(renderTimer, &QTimer::timeout, this, [this]() {
            renderScene(true);
        });

        renderScene(false);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.drawImage(rect(), frameBuffer);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            dragging = true;
            lastMousePos = e->pos();
        }
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        if (dragging) {
            QPoint delta = e->pos() - lastMousePos;
            lastMousePos = e->pos();
            camYaw -= delta.x() * 0.01;
            camPitch = std::clamp(camPitch + delta.y() * 0.01, 0.08, 1.3);
            renderTimer->start(50);
        }
    }

    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            dragging = false;
            renderTimer->stop();
            renderScene(false);
        }
    }

    void wheelEvent(QWheelEvent* e) override {
        camDist = std::clamp(camDist - e->angleDelta().y() * 0.005, 4.5, 35.0);
        renderTimer->start(50);
    }

    void resizeEvent(QResizeEvent*) override {
        renderScene(false);
    }

private:
    QImage frameBuffer;
    bool dragging = false;
    QPoint lastMousePos;
    QTimer* renderTimer;

    double camYaw = 0.55;
    double camPitch = 0.35;
    double camDist = 18.0;
    const Vec3 lampPos = Vec3(-3.3, 3.35, 1.2);
    const Vec3 treePos = Vec3(0.0, 0.0, -3.2);
    const Vec3 waterCenter = Vec3(8.0, 0.0, 0.0);
    const double waterRadius = 3.0;


    const Vec3 fenceLightPos = Vec3(4.0, 2.0, 4.0);

    HitInfo traceScene(const Ray& ray, bool skipHouseShadow = false) const {
        HitInfo closest;
        auto update = [&](const HitInfo& h) {
            if (h.hit && h.t < closest.t) closest = h;
        };

        if (std::abs(ray.dir.y) > 1e-6) {
            double t = -ray.origin.y / ray.dir.y;
            if (t > 1e-4 && t < closest.t) {
                Vec3 p = ray.origin + ray.dir * t;
                double dx = p.x - waterCenter.x;
                double dz = p.z - waterCenter.z;
                bool insideWater = (dx * dx + dz * dz < waterRadius * waterRadius);

                if (!insideWater && std::abs(p.x) < 50.0 && std::abs(p.z) < 50.0) {
                    closest.hit = true;
                    closest.t = t;
                    closest.point = p;
                    closest.normal = Vec3(0, 1, 0);
                    closest.color = getGrassColor();
                    closest.mat = MAT_GRASS;
                }
            }
        }

        update(intersectWater(ray, waterCenter, waterRadius));


        if (!skipHouseShadow) {
            update(intersectBox(ray, Vec3(-1.8, 0.0, -1.5), Vec3(1.8, 2.4, 1.5), Vec3(0.7, 0.25, 0.2), MAT_BRICK));
            update(intersectPrismRoof(ray, -2.05, 2.05, -1.75, 1.75, 2.4, 3.8, Vec3(0.42, 0.44, 0.48)));
        }

        update(intersectBox(ray, Vec3(-0.45, 0.0, 1.48), Vec3(0.45, 1.65, 1.54), Vec3(0.35, 0.36, 0.38)));
        update(intersectSphere(ray, Vec3(0.32, 0.82, 1.57), 0.05, Vec3(0.85, 0.75, 0.2)));

        Vec3 winColor(0.45, 0.78, 0.96);
        update(intersectBox(ray, Vec3(-1.45, 0.85, 1.48), Vec3(-0.75, 1.65, 1.53), winColor, MAT_GLASS));
        update(intersectBox(ray, Vec3( 0.75, 0.85, 1.48), Vec3( 1.45, 1.65, 1.53), winColor, MAT_GLASS));
        update(intersectBox(ray, Vec3(-1.83, 0.85, -0.55), Vec3(-1.78, 1.65, 0.55), winColor, MAT_GLASS));
        update(intersectBox(ray, Vec3( 1.78, 0.85, -0.55), Vec3( 1.83, 1.65, 0.55), winColor, MAT_GLASS));
        update(intersectBox(ray, Vec3(-0.65, 0.85, -1.53), Vec3( 0.65, 1.65, -1.48), winColor, MAT_GLASS));

        update(intersectBox(ray, Vec3(-3.42, 0.0, 1.08), Vec3(-3.18, 3.1, 1.32), Vec3(0.18, 0.19, 0.22), MAT_SOLID, false));
        update(intersectSphere(ray, lampPos, 0.28, Vec3(1.0, 0.95, 0.7), MAT_EMISSIVE, false));

        Vec3 snowColor(0.95, 0.97, 1.0);
        update(intersectSphere(ray, Vec3(3.2, 0.55, 1.0), 0.58, snowColor));
        update(intersectSphere(ray, Vec3(3.2, 1.42, 1.0), 0.42, snowColor));
        update(intersectSphere(ray, Vec3(3.2, 2.06, 1.0), 0.30, snowColor));
        update(intersectTaperedBox(ray, Vec3(3.2, 2.31, 1.0), 0.38, 0.26, 0.36, Vec3(0.85, 0.15, 0.15)));

        Vec3 coalColor(0.1, 0.1, 0.12);
        update(intersectSphere(ray, Vec3(3.09, 2.13, 1.27), 0.038, coalColor));
        update(intersectSphere(ray, Vec3(3.31, 2.13, 1.27), 0.038, coalColor));
        update(intersectSphere(ray, Vec3(3.11, 1.98, 1.27), 0.024, coalColor));
        update(intersectSphere(ray, Vec3(3.16, 1.95, 1.285), 0.024, coalColor));
        update(intersectSphere(ray, Vec3(3.24, 1.95, 1.285), 0.024, coalColor));
        update(intersectSphere(ray, Vec3(3.29, 1.98, 1.27), 0.024, coalColor));

        Vec3 fenceColor(0.45, 0.26, 0.12);
        double fMinX = -4.6, fMaxX = 4.6;
        double fMinZ = -5.0, fMaxZ = 3.8;

        update(intersectBox(ray, Vec3(fMinX, 0.0, fMinZ - 0.05), Vec3(fMaxX, 0.7, fMinZ + 0.05), fenceColor));
        update(intersectBox(ray, Vec3(fMinX - 0.05, 0.0, fMinZ), Vec3(fMinX + 0.05, 0.7, fMaxZ), fenceColor));
        update(intersectBox(ray, Vec3(fMaxX - 0.05, 0.0, fMinZ), Vec3(fMaxX + 0.05, 0.7, fMaxZ), fenceColor));
        update(intersectBox(ray, Vec3(fMinX, 0.0, fMaxZ - 0.05), Vec3(-0.8, 0.7, fMaxZ + 0.05), fenceColor));
        update(intersectBox(ray, Vec3(0.8, 0.0, fMaxZ - 0.05), Vec3(fMaxX, 0.7, fMaxZ + 0.05), fenceColor));

        Vec3 treeGreen(0.1, 0.5, 0.1);
        double tx = treePos.x;
        double tz = treePos.z;

        update(intersectBox(ray, Vec3(tx - 0.15, 0.0, tz - 0.15), Vec3(tx + 0.15, 0.8, tz + 0.15), Vec3(0.3, 0.15, 0.05)));
        update(intersectCone(ray, Vec3(tx, 0.6, tz), 1.3, 1.8, treeGreen, MAT_TREE));
        update(intersectCone(ray, Vec3(tx, 1.8, tz), 0.9, 1.6, treeGreen, MAT_TREE));
        update(intersectCone(ray, Vec3(tx, 2.8, tz), 0.6, 1.4, treeGreen, MAT_TREE));

        Vec3 red(1.0, 0.1, 0.1);
        Vec3 yellow(1.0, 1.0, 0.1);
        Vec3 blue(0.1, 0.3, 1.0);
        Vec3 pink(1.0, 0.2, 0.8);

        update(intersectSphere(ray, Vec3(tx + 0.8, 1.0, tz + 0.8), 0.1, red, MAT_EMISSIVE));
        update(intersectSphere(ray, Vec3(tx - 0.8, 0.9, tz + 0.6), 0.1, yellow, MAT_EMISSIVE));
        update(intersectSphere(ray, Vec3(tx + 0.5, 1.2, tz - 0.9), 0.1, blue, MAT_EMISSIVE));
        update(intersectSphere(ray, Vec3(tx - 0.7, 1.1, tz - 0.7), 0.1, pink, MAT_EMISSIVE));

        update(intersectSphere(ray, Vec3(tx + 0.6, 2.2, tz + 0.5), 0.09, blue, MAT_EMISSIVE));
        update(intersectSphere(ray, Vec3(tx - 0.5, 2.0, tz + 0.7), 0.09, red, MAT_EMISSIVE));
        update(intersectSphere(ray, Vec3(tx + 0.4, 2.4, tz - 0.5), 0.09, yellow, MAT_EMISSIVE));

        update(intersectSphere(ray, Vec3(tx + 0.3, 3.2, tz + 0.3), 0.08, pink, MAT_EMISSIVE));
        update(intersectSphere(ray, Vec3(tx - 0.3, 3.1, tz + 0.3), 0.08, blue, MAT_EMISSIVE));

        Vec3 starPos = Vec3(tx, 4.2, tz);
        Vec3 starColor(1.0, 0.0, 0.0);
        update(intersectBox(ray, Vec3(starPos.x - 0.15, starPos.y - 0.15, starPos.z - 0.05),
                            Vec3(starPos.x + 0.15, starPos.y + 0.15, starPos.z + 0.05), starColor, MAT_EMISSIVE));
        update(intersectBox(ray, Vec3(starPos.x - 0.25, starPos.y - 0.05, starPos.z - 0.05),
                            Vec3(starPos.x + 0.25, starPos.y + 0.05, starPos.z + 0.05), starColor, MAT_EMISSIVE));

        return closest;
    }

    bool isInShadow(const Vec3& origin, const Vec3& dir, double maxDist, bool skipHouse = false) const {
        Ray shadowRay{origin, dir};
        HitInfo h = traceScene(shadowRay, skipHouse);
        return h.hit && h.castShadow && h.t < maxDist;
    }

    Vec3 reflect(const Vec3& I, const Vec3& N) const {
        return I - N * 2.0 * I.dot(N);
    }

    Vec3 computePixelColor(const Ray& ray, int depth = 0, bool isPreview = false) const {
        HitInfo hit = traceScene(ray);

        if (!hit.hit) {
            double t = 0.5 * (ray.dir.y + 1.0);
            return Vec3(0.08, 0.11, 0.22) * (1.0 - t) + Vec3(0.22, 0.35, 0.58) * t;
        }

        if (hit.mat == MAT_EMISSIVE) {
            return hit.color;
        }

        if (hit.mat == MAT_WATER && depth < 2 && !isPreview) {
            Vec3 reflectDir = reflect(ray.dir, hit.normal).normalize();
            Ray reflectRay{hit.point + hit.normal * 1e-3, reflectDir};
            Vec3 reflectedColor = computePixelColor(reflectRay, depth + 1, isPreview);
            return reflectedColor * 0.85;
        }

        if (hit.mat == MAT_WATER && isPreview) {
            return hit.color;
        }

        Vec3 baseColor = hit.color;
        if (hit.mat == MAT_BRICK) {
            baseColor = getBrickColor(hit.point, hit.normal);
        }

        Vec3 finalColor = baseColor * 0.22;

        Vec3 toLamp = lampPos - hit.point;
        double distToLamp = toLamp.length();
        Vec3 lampDir = toLamp / distToLamp;

        if (!isPreview) {
            Vec3 moonDir = Vec3(0.4, 0.8, 0.5).normalize();
            double moonDiff = std::max(0.0, hit.normal.dot(moonDir));
            if (moonDiff > 0.0) {
                if (!isInShadow(hit.point + hit.normal * 1e-3, moonDir, 50.0)) {
                    finalColor = finalColor + baseColor * Vec3(0.32, 0.36, 0.48) * moonDiff;
                }
            }


            bool skipHouseShadow = (hit.point.x < 0.0);

            double lampDiff = std::max(0.0, hit.normal.dot(lampDir));
            if (lampDiff > 0.0) {
                if (!isInShadow(hit.point + hit.normal * 1e-3, lampDir, distToLamp - 0.3, skipHouseShadow)) {
                    double attenuation = 1.0 / (1.0 + 0.06 * distToLamp * distToLamp);
                    Vec3 lampLightColor(1.0, 0.88, 0.55);
                    finalColor = finalColor + baseColor * lampLightColor * (lampDiff * attenuation * 2.4);
                }
            }

            // Свет для забора справа
            Vec3 toFenceLight = fenceLightPos - hit.point;
            double distToFenceLight = toFenceLight.length();
            Vec3 fenceLightDir = toFenceLight / distToFenceLight;
            double fenceLampDiff = std::max(0.0, hit.normal.dot(fenceLightDir));
            if (fenceLampDiff > 0.0) {
                if (!isInShadow(hit.point + hit.normal * 1e-3, fenceLightDir, distToFenceLight - 0.3)) {
                    double attenuation = 1.0 / (1.0 + 0.1 * distToFenceLight * distToFenceLight);
                    Vec3 fenceLightColor(1.0, 0.9, 0.7);
                    finalColor = finalColor + baseColor * fenceLightColor * (fenceLampDiff * attenuation * 2.0);
                }
            }
        } else {
            double lampDiff = std::max(0.0, hit.normal.dot(lampDir));
            if (lampDiff > 0.0) {
                double attenuation = 1.0 / (1.0 + 0.06 * distToLamp * distToLamp);
                Vec3 lampLightColor(1.0, 0.88, 0.55);
                finalColor = finalColor + baseColor * lampLightColor * (lampDiff * attenuation * 2.4);
            }

            Vec3 toFenceLight = fenceLightPos - hit.point;
            double distToFenceLight = toFenceLight.length();
            Vec3 fenceLightDir = toFenceLight / distToFenceLight;
            double fenceLampDiff = std::max(0.0, hit.normal.dot(fenceLightDir));
            if (fenceLampDiff > 0.0) {
                double attenuation = 1.0 / (1.0 + 0.1 * distToFenceLight * distToFenceLight);
                Vec3 fenceLightColor(1.0, 0.9, 0.7);
                finalColor = finalColor + baseColor * fenceLightColor * (fenceLampDiff * attenuation * 2.0);
            }
        }

        if (hit.mat == MAT_GLASS) {
            Vec3 halfVec = (lampDir - ray.dir).normalize();
            double spec = std::pow(std::max(0.0, hit.normal.dot(halfVec)), 32.0);
            finalColor = finalColor + Vec3(0.8, 0.9, 1.0) * spec * 0.6;
        }

        return Vec3(
            std::clamp(finalColor.x, 0.0, 1.0),
            std::clamp(finalColor.y, 0.0, 1.0),
            std::clamp(finalColor.z, 0.0, 1.0)
            );
    }

    void renderScene(bool lowResPreview) {
        int scale = lowResPreview ? 5 : 1;
        int w = std::max(1, width() / scale);
        int h = std::max(1, height() / scale);

        if (frameBuffer.width() != w || frameBuffer.height() != h) {
            frameBuffer = QImage(w, h, QImage::Format_RGB32);
        }

        Vec3 target(0.0, 1.5, 0.0);
        Vec3 camPos(
            target.x + camDist * std::cos(camPitch) * std::sin(camYaw),
            target.y + camDist * std::sin(camPitch),
            target.z + camDist * std::cos(camPitch) * std::cos(camYaw)
            );

        Vec3 forward = (target - camPos).normalize();
        Vec3 right = forward.cross(Vec3(0, 1, 0)).normalize();
        Vec3 up = right.cross(forward).normalize();

        double aspect = static_cast<double>(w) / h;
        double fovScale = std::tan(45.0 * 0.5 * M_PI / 180.0);

        std::vector<int> rows(h);
        for (int y = 0; y < h; ++y) rows[y] = y;

        QtConcurrent::blockingMap(rows, [&](int y) {
            QRgb* line = reinterpret_cast<QRgb*>(frameBuffer.scanLine(y));
            double py = (1.0 - 2.0 * (y + 0.5) / h) * fovScale;
            for (int x = 0; x < w; ++x) {
                double px = (2.0 * (x + 0.5) / w - 1.0) * aspect * fovScale;
                Vec3 rayDir = (forward + right * px + up * py).normalize();
                Vec3 col = computePixelColor(Ray{camPos, rayDir}, 0, lowResPreview);
                line[x] = qRgb(
                    static_cast<int>(col.x * 255.0),
                    static_cast<int>(col.y * 255.0),
                    static_cast<int>(col.z * 255.0)
                    );
            }
        });

        update();
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    SceneWidget widget;
    widget.show();
    return app.exec();
}
