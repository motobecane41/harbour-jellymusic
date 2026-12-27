#include "downloads.h"
#include "imagecache.h"
#include "jellyfinclient.h"

#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QStandardPaths>

static QString key(const QString &value)
{
    return QString::fromLatin1(QCryptographicHash::hash(
        value.toUtf8(), QCryptographicHash::Sha256).toHex());
}

Downloads::Downloads(JellyfinClient &client) : m_client(client)
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(60000);
    connect(&m_timeout, &QTimer::timeout, this, &Downloads::cancel);
    connect(&client, &JellyfinClient::connectedChanged, this, &Downloads::restore);
    restore();
}

QString Downloads::path(const QString &id) const
{
    return m_dir + "/" + key(id) + ".audio";
}

void Downloads::append(QVariantMap track, qint64 size)
{
    const QString id = track.value("trackId").toString();
    track["url"] = QUrl::fromLocalFile(path(id)).toString();
    const QString image = track.value("imageId").toString();
    track["albumImage"] = image;
    const QString coverPath = m_dir + "/" + key(image) + ".cover";
    track["imageId"] = QFileInfo(coverPath).size() > 0
            ? QUrl::fromLocalFile(coverPath).toString() : QString();
    track["bytes"] = size;
    m_bytes += size;
    m_ids.append(id);
    m_tracks.append(track);
}

void Downloads::restore()
{
    cancel();
    m_message.clear();
    m_tracks.clear();
    m_ids.clear();
    m_bytes = 0;
    m_dir.clear();
    if (m_client.connected()) {
        m_dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                + "/offline/" + key(m_client.serverUrl() + "\n" + m_client.userId());
        const QDir dir(m_dir);
        const auto files = dir.entryInfoList(QStringList() << "*.audio.json",
                                             QDir::Files, QDir::Time | QDir::Reversed);
        for (const QFileInfo &info : files) {
            QFile file(info.filePath());
            if (!file.open(QIODevice::ReadOnly))
                continue;
            const QVariantMap track = QJsonDocument::fromJson(file.readAll()).object().toVariantMap();
            const QString id = track.value("trackId").toString();
            const qint64 size = QFileInfo(path(id)).size();
            if (!id.isEmpty() && info.filePath() == path(id) + ".json"
                    && size > 0 && size == track.value("bytes").toLongLong())
                append(track, size);
        }
    }
    emit tracksChanged();
    emit statusChanged();
}

QString Downloads::status() const
{
    if (m_queue.isEmpty())
        return m_message;
    return tr("%1 en attente · %2").arg(pending())
            .arg(m_queue.first().toMap().value("trkTitle").toString())
            + (m_progress < 0 ? QString() : QString(" · %1 %").arg(m_progress));
}

void Downloads::add(const QVariantList &tracks)
{
    if (m_dir.isEmpty())
        return;
    if (m_queue.isEmpty())
        m_failures = 0;
    for (const QVariant &value : tracks) {
        QVariantMap track = value.toMap();
        const QString id = track.value("trackId").toString();
        if (id.isEmpty())
            continue;
        if (m_ids.contains(id)) {
            cover(track.value("imageId").toString());
            continue;
        }
        track.remove("url"); // never persist a stream URL or token
        if (!m_queue.contains(track))
            m_queue.append(track);
    }
    if (!m_reply)
        next();
    emit statusChanged();
}

void Downloads::next()
{
    if (m_queue.isEmpty()) {
        m_message = m_failures ? tr("%1 téléchargement(s) en échec.").arg(m_failures)
                               : tr("Disponible hors connexion");
        emit statusChanged();
        return;
    }
    const QString id = m_queue.first().toMap().value("trackId").toString();
    m_file.setFileName(path(id));
    if (!QDir().mkpath(m_dir) || !m_file.open(QIODevice::WriteOnly)) {
        cancel();
        m_message = tr("Impossible de créer le fichier. Vérifiez le stockage.");
        emit statusChanged();
        return;
    }
    m_progress = -1;
    m_reply = m_network.get(QNetworkRequest(QUrl(m_client.streamUrl(id))));
    m_reply->setReadBufferSize(256 * 1024);
    connect(m_reply, &QNetworkReply::readyRead, this, &Downloads::drain);
    connect(m_reply, &QNetworkReply::finished, this, &Downloads::finish);
    connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 done, qint64 total) {
        if (total > 0 && m_progress != done * 100 / total) {
            m_progress = done * 100 / total;
            emit statusChanged();
        }
    });
    m_timeout.start();
    emit statusChanged();
}

void Downloads::drain()
{
    m_timeout.start();
    const QByteArray data = m_reply->readAll();
    if (m_file.write(data) != data.size()) {
        cancel();
        m_message = tr("Écriture impossible. Vérifiez l’espace libre.");
        emit statusChanged();
    }
}

void Downloads::finish()
{
    if (m_reply->bytesAvailable())
        drain();
    if (!m_reply)
        return;
    m_timeout.stop();
    QVariantMap track = m_queue.takeFirst().toMap();
    const QString fileName = m_file.fileName();
    const qint64 size = m_file.pos();
    const QVariant length = m_reply->header(QNetworkRequest::ContentLengthHeader);
    const QString type = m_reply->header(QNetworkRequest::ContentTypeHeader).toString().toLower();
    const bool valid = m_reply->error() == QNetworkReply::NoError
            && m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200
            && !type.startsWith("text/") && !type.contains("json")
            && size > 0 && (!length.isValid() || length.toLongLong() == size);
    m_reply->deleteLater();
    m_reply = nullptr;
    if (!valid)
        m_file.cancelWriting();
    if (m_file.commit() && valid) {
        track["bytes"] = size;
        QSaveFile metadata(fileName + ".json");
        const QByteArray json = QJsonDocument::fromVariant(track).toJson();
        if (metadata.open(QIODevice::WriteOnly) && metadata.write(json) == json.size()
                && metadata.commit()) {
            append(track, size);
            cover(track.value("imageId").toString());
            emit tracksChanged();
        } else {
            QFile::remove(fileName);
            ++m_failures;
        }
    } else {
        ++m_failures;
    }
    next();
}

void Downloads::cancel()
{
    m_timeout.stop();
    m_queue.clear();
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
        m_file.cancelWriting();
        m_file.commit();
    }
    m_message = tr("Téléchargement interrompu");
    emit statusChanged();
}

void Downloads::remove(const QString &id)
{
    const int index = m_ids.indexOf(id);
    if (index < 0)
        return;
    const QString fileName = path(id);
    if (QFile::exists(fileName) && !QFile::remove(fileName)) {
        m_message = tr("Suppression impossible");
        emit statusChanged();
        return;
    }
    QFile::remove(fileName + ".json");
    m_ids.removeAt(index);
    const QVariantMap track = m_tracks.takeAt(index).toMap();
    m_bytes -= track.value("bytes").toLongLong();
    const auto image = track.value("albumImage").toString();
    bool used = false;
    for (const auto &row : m_tracks)
        used |= row.toMap().value("albumImage").toString() == image;
    if (!used && !image.isEmpty())
        QFile::remove(m_dir + "/" + key(image) + ".cover");
    m_message.clear();
    emit removed(track.value("url").toString());
    emit tracksChanged();
    emit statusChanged();
}

void Downloads::cover(const QString &image)
{
    const QString destination = m_dir + "/" + key(image) + ".cover";
    if (image.isEmpty() || m_covers.contains(destination) || QFileInfo(destination).size() > 0)
        return;
    m_covers.insert(destination);
    auto loader = new CoverLoader(this);
    const auto folder = m_dir;
    connect(loader, &CoverLoader::finished, this, [=]() {
        loader->deleteLater();
        m_covers.remove(destination);
        if (folder != m_dir || loader->url().isEmpty())
            return;
        bool copied = false;
        for (auto &row : m_tracks) {
            auto track = row.toMap();
            if (track.value("albumImage").toString() != image)
                continue;
            if (!copied && !QFile::copy(QUrl(loader->url()).toLocalFile(), destination))
                return;
            copied = true;
            track["imageId"] = QUrl::fromLocalFile(destination).toString();
            row = track;
        }
        if (copied)
            emit tracksChanged();
    });
    loader->load(m_client.imageUrl(image, 640));
}
