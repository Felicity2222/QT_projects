#include "NetworkTileSource.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QTimer>
#include <QUrl>
#include <QImage>
#include <memory>
#include <utility>

namespace Adapters {

namespace {
thread_local std::unique_ptr<QNetworkAccessManager> t_networkManager;
}

NetworkTileSource::NetworkTileSource(std::string urlTemplate, std::string userAgent)
    : m_urlTemplate(std::move(urlTemplate))
    , m_userAgent(std::move(userAgent)) {
}

std::optional<Core::TileData> NetworkTileSource::fetchTile(
    const Core::TileId& id,
    const UseCases::ICancellationToken& token) {

    if (token.isCancelled()) {
        return std::nullopt;
    }

    QString urlStr = QString::fromStdString(m_urlTemplate);
    urlStr.replace("{z}", QString::number(id.zoom));
    urlStr.replace("{x}", QString::number(id.x));
    urlStr.replace("{y}", QString::number(id.y));

    QUrl requestUrl(urlStr);
    if (!requestUrl.isValid()) {
        return std::nullopt;
    }

    if (!t_networkManager) {
        t_networkManager = std::make_unique<QNetworkAccessManager>();
    }

    QNetworkRequest request(requestUrl);
    request.setRawHeader("User-Agent", m_userAgent.c_str());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply* reply = t_networkManager->get(request);
    if (!reply) {
        return std::nullopt;
    }

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    QTimer cancelChecker;
    cancelChecker.setInterval(25);
    QObject::connect(&cancelChecker, &QTimer::timeout, [&]() {
        if (token.isCancelled()) {
            reply->abort();
            loop.quit();
        }
    });
    cancelChecker.start();

    loop.exec();
    cancelChecker.stop();

    struct ReplyGuard {
        QNetworkReply* r;
        ~ReplyGuard() {
            if (r) {
                r->deleteLater();
            }
        }
    } guard{reply};

    if (token.isCancelled() || reply->error() != QNetworkReply::NoError) {
        return std::nullopt;
    }

    const QByteArray responseData = reply->readAll();
    if (responseData.isEmpty()) {
        return std::nullopt;
    }

    QImage img;
    if (!img.loadFromData(responseData)) {
        return std::nullopt;
    }

    if (img.format() != QImage::Format_RGBA8888) {
        img = img.convertToFormat(QImage::Format_RGBA8888);
    }

    const size_t byteCount = static_cast<size_t>(img.sizeInBytes());
    const uint8_t* rawBits = img.constBits();
    std::vector<uint8_t> pixelBuffer(rawBits, rawBits + byteCount);

    return Core::TileData(img.width(), img.height(), std::move(pixelBuffer));
}

}
