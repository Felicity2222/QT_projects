#pragma once

namespace Core {


struct Viewport {
    double centerX = 128.0;   ///< Center X in world pixels at given zoom
    double centerY = 128.0;   ///< Center Y in world pixels at given zoom
    int zoom = 0;             ///< Current zoom level [0..19]
    int viewWidth = 800;      ///< Viewport screen width in pixels
    int viewHeight = 600;     ///< Viewport screen height in pixels

    Viewport() = default;
    Viewport(double cx, double cy, int z, int w, int h) noexcept
        : centerX(cx), centerY(cy), zoom(z), viewWidth(w), viewHeight(h) {}

    double left() const noexcept { return centerX - (viewWidth / 2.0); }
    double right() const noexcept { return centerX + (viewWidth / 2.0); }
    double top() const noexcept { return centerY - (viewHeight / 2.0); }
    double bottom() const noexcept { return centerY + (viewHeight / 2.0); }
};

} // namespace Core
