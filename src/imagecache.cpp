#include "imagecache.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QHash>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>

namespace {

// One manager shared by all loaders: connection reuse, single queue.
QNetworkAccessManager *sharedManager()
{
    static QNetworkAccessManager *nam = new QNetworkAccessManager;
    return nam;
}

QString cacheDir()
{
    const QString dir =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/cache";
    QDir().mkpath(dir);
    return dir;
}

// Cache key: the URL embeds the API key, so hash it instead of storing it.
QString cachePath(const QString &url)
{
    const QString key = QString::fromLatin1(
            QCryptographicHash::hash(url.toUtf8(), QCryptographicHash::Md5).toHex());
    return cacheDir() + "/" + key + ".img";
}

// One-shot pruning: drop covers older than 30 days at the first use of a run.
void pruneOldCovers()
{
    static bool done = false;
    if (done)
        return;
    done = true;

    const QDir dir(cacheDir());
    const QDateTime cutoff = QDateTime::currentDateTime().addDays(-30);
    const QList<QFileInfo> files = dir.entryInfoList(QDir::Files, QDir::Time);
    qint64 kept = 0;
    for (int i = 0; i < files.size(); ++i) {
        if (files.at(i).lastModified() < cutoff || (kept += files.at(i).size()) > 128LL * 1024 * 1024)
            QFile::remove(files.at(i).filePath());
    }
}

} // namespace

CoverLoader::CoverLoader(QObject *parent)
    : QObject(parent)
{
    pruneOldCovers();
}

void CoverLoader::load(const QString &url)
{
    if (url.trimmed().isEmpty()) {
        clear();
        return;
    }
    if (url == m_pendingUrl)
        return;

    // Cache hit: show the local copy immediately.
    const QString path = cachePath(url);
    if (QFileInfo(path).size() > 0) {
        m_pendingUrl.clear();
        const QString local = QUrl::fromLocalFile(path).toString();
        if (m_url != local) {
            m_url = local;
            emit urlChanged();
        }
        emit finished();
        return;
    }

    // Not cached: hide the stale artwork and fetch it in the background.
    if (!m_url.isEmpty()) {
        m_url.clear();
        emit urlChanged();
    }
    startDownload(url);
}

void CoverLoader::clear()
{
    m_pendingUrl.clear();
    if (!m_url.isEmpty()) {
        m_url.clear();
        emit urlChanged();
    }
}

void CoverLoader::startDownload(const QString &url)
{
    m_pendingUrl = url;

    static QHash<QString, QNetworkReply *> active;
    auto reply = active.value(url);
    if (!reply) {
        reply = sharedManager()->get(QNetworkRequest(QUrl(url)));
        active.insert(url, reply);
        // Write once, even if the initiating delegate has scrolled out of view.
        connect(reply, &QNetworkReply::finished, reply, [reply, url]() {
            active.remove(url);
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError)
                return;
            const auto data = reply->readAll();
            QSaveFile file(cachePath(url));
            if (!data.isEmpty() && file.open(QIODevice::WriteOnly)
                    && file.write(data) == data.size())
                file.commit();
        });
    }
    connect(reply, &QNetworkReply::finished, this, [this, url]() {
        if (m_pendingUrl != url)
            return;
        m_pendingUrl.clear();
        const auto path = cachePath(url);
        if (QFileInfo(path).size() > 0) {
            m_url = QUrl::fromLocalFile(path).toString();
            emit urlChanged();
        }
        emit finished();
    });
}
