#pragma once

#include <cstdint>
#include <vector>
#include <utility>

namespace Core {

class TileData {
public:
    static constexpr int DEFAULT_SIZE = 256;

    TileData() = default;

    TileData(int width, int height, std::vector<uint8_t> pixels)
        : m_width(width), m_height(height), m_pixels(std::move(pixels)) {}

    int width() const noexcept { return m_width; }
    int height() const noexcept { return m_height; }
    bool isValid() const noexcept { 
        return m_width > 0 && m_height > 0 && 
               m_pixels.size() == static_cast<size_t>(m_width * m_height * 4); 
    }

    const uint8_t* data() const noexcept { return m_pixels.data(); }
    uint8_t* data() noexcept { return m_pixels.data(); }
    size_t byteSize() const noexcept { return m_pixels.size(); }
    const std::vector<uint8_t>& pixels() const noexcept { return m_pixels; }

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<uint8_t> m_pixels;
};

} // namespace Core
