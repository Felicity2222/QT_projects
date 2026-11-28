#include "DiskTileCache.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDirIterator>
#include <QImage>
#include <QDateTime>
#include <QThread>
#include <algorithm>
#include <vector>

namespace Adapters {

DiskTileCache::DiskTileCache(std::string cacheRootPath, uint64_t maxSizeBytes)
    : m_cacheRoot(std::move(cacheRootPath))
    , m_maxSizeBytes(maxSizeBytes) {

    if (m_cacheRoot.empty()) {
        QString defaultCache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        if (defaultCache.isEmpty()) {
            defaultCache = QDir::tempPath() + "/QtTileMapApp";
        }
        m_cacheRoot = (defaultCache + "/tiles").toStdString();
    }

    QDir().mkpath(QString::fromStdString(m_cacheRoot));
}

std::string DiskTileCache::buildFilePath(const std::string& sourceId, const Core::TileId& id) const {
    return m_cacheRoot + "/" + sourceId + "/" +
           std::to_string(id.zoom) + "/" +
           std::to_string(id.x) + "/" +
           std::to_string(id.y) + ".png";
}

std::optional<Core::TileData> DiskTileCache::get(
    const std::string& sourceId,
    const Core::TileId& id) const {

    std::string pathStr = buildFilePath(sourceId, id);
    QString qPath = QString::fromStdString(pathStr);

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!QFile::exists(qPath)) {
            return std::nullopt;
        }
    }

    QImage img;
    if (!img.load(qPath, "PNG")) {
        return std::nullopt;
    }

    if (img.format() != QImage::Format_RGBA8888) {
        img = img.convertToFormat(QImage::Format_RGBA8888);
    }

    const size_t byteCount = static_cast<size_t>(img.sizeInBytes());
    const uint8_t* rawBits = img.constBits();
    std::vector<uint8_t> buffer(rawBits, rawBits + byteCount);

    return Core::TileData(img.width(), img.height(), std::move(buffer));
}

void DiskTileCache::put(
    const std::string& sourceId,
    const Core::TileId& id,
    const Core::TileData& data) {

    if (!data.isValid()) {
        return;
    }

    std::string pathStr = buildFilePath(sourceId, id);
    QString qPath = QString::fromStdString(pathStr);
    QFileInfo fileInfo(qPath);

    QImage img(data.data(), data.width(), data.height(), QImage::Format_RGBA8888);

    QString tempPath = qPath + QString(".tmp.%1.%2")
        .arg(reinterpret_cast<quintptr>(QThread::currentThread()))
        .arg(reinterpret_cast<quintptr>(&data));

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        QDir().mkpath(fileInfo.absolutePath());
    }

    if (!img.save(tempPath, "PNG")) {
        QFile::remove(tempPath);
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (QFile::exists(qPath)) {
            QFile::remove(qPath);
        }
        QFile::rename(tempPath, qPath);
    }
}

bool DiskTileCache::contains(const std::string& sourceId, const Core::TileId& id) const {
    QString qPath = QString::fromStdString(buildFilePath(sourceId, id));
    std::lock_guard<std::mutex> lock(m_mutex);
    return QFile::exists(qPath);
}

void DiskTileCache::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);
    QDir dir(QString::fromStdString(m_cacheRoot));
    if (dir.exists()) {
        dir.removeRecursively();
        dir.mkpath(".");
    }
}

uint64_t DiskTileCache::currentDiskUsageBytes() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint64_t totalBytes = 0;

    QDirIterator it(QString::fromStdString(m_cacheRoot),
                    QStringList() << "*.png",
                    QDir::Files,
                    QDirIterator::Subdirectories);

    while (it.hasNext()) {
        it.next();
        totalBytes += static_cast<uint64_t>(it.fileInfo().size());
    }

    return totalBytes;
}

void DiskTileCache::enforceQuota() {
    std::lock_guard<std::mutex> lock(m_mutex);

    struct FileEntry {
        QString path;
        qint64 size;
        QDateTime mtime;
    };

    std::vector<FileEntry> entries;
    uint64_t totalBytes = 0;

    QDirIterator it(QString::fromStdString(m_cacheRoot),
                    QStringList() << "*.png",
                    QDir::Files,
                    QDirIterator::Subdirectories);

    while (it.hasNext()) {
        it.next();
        QFileInfo fi = it.fileInfo();
        qint64 sz = fi.size();
        totalBytes += static_cast<uint64_t>(sz);
        entries.push_back({fi.absoluteFilePath(), sz, fi.lastModified()});
    }

    if (totalBytes <= m_maxSizeBytes) {
        return;
    }

    std::sort(entries.begin(), entries.end(), [](const FileEntry& a, const FileEntry& b) {
        return a.mtime < b.mtime;
    });

    const uint64_t targetBytes = (m_maxSizeBytes * 80) / 100;
    for (const auto& entry : entries) {
        if (totalBytes <= targetBytes) {
            break;
        }
        if (QFile::remove(entry.path)) {
            totalBytes -= static_cast<uint64_t>(entry.size);
        }
    }
}

}
