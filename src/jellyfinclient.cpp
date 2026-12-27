#include "jellyfinclient.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>

namespace {

// Session storage: a JSON file in the app data directory (proven writable
// under Sailjail; QSettings' location was unreliable inside the sandbox).
QString sessionPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + "/session.json";
}

QJsonObject readSession()
{
    QFile file(sessionPath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        file.close();
        if (doc.isObject())
            return doc.object();
    }
    return QJsonObject();
}

void writeSession(const QJsonObject &session)
{
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QFile file(sessionPath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(session).toJson());
        file.close();
    }
}

void clearSession()
{
    QFile::remove(sessionPath());
}

} // namespace

JellyfinClient::JellyfinClient(QObject *parent)
    : QObject(parent)
    , m_authIsKey(false)
    , m_busy(false)
    , m_genresRetried(false)
    , m_pageStart(0)
{
    // Restore a previous session (the password is never stored, only the token)
    const QJsonObject session = readSession();
    m_serverUrl = jsonValue(session, "serverUrl").toString();
    m_username = jsonValue(session, "username").toString();
    m_token = jsonValue(session, "token").toString();
    m_userId = jsonValue(session, "userId").toString();
    m_authIsKey = jsonValue(session, "authIsKey").toBool();
    m_musicLibraryId = jsonValue(session, "musicLibraryId").toString();
    m_musicLibraryName = jsonValue(session, "musicLibraryName").toString();
    if (!m_serverUrl.isEmpty())
        emit serverUrlChanged();
    if (!m_username.isEmpty())
        emit usernameChanged();
    emit connectedChanged();
    if (connected()) {
        qInfo("JellyMusic: session restaurée sur %s (clé API: %s, user %s)",
              qPrintable(m_serverUrl), m_authIsKey ? "oui" : "non",
              qPrintable(m_userId));
        if (m_musicLibraryId.isEmpty())
            loadLibraries();   // pick a music library if none stored yet
    }
}

void JellyfinClient::setError(const QString &text)
{
    if (m_error != text) {
        m_error = text;
        emit errorChanged();
    }
}

void JellyfinClient::setBusy(bool busy)
{
    busy = busy || m_pending.size() > m_pending.count(Recent) + m_pending.count(Lyrics);
    if (m_busy != busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void JellyfinClient::applyAuth(QNetworkRequest *request)
{
    const QByteArray scheme = "MediaBrowser Client=\"JellyMusic\", Device=\"SailfishOS\", "
                              "DeviceId=\"harbour-jellymusic\", Version=\"4.4\"";
    // Standard Authorization header for BOTH modes (API key or session token).
    // Jellyfin 12 ignores the legacy X-Emby-Authorization header: it answers
    // 400 on /Users/AuthenticateByName and 401 on every API route (verified
    // with curl on 12.4, 2026-12-20). Classic 10.x servers also accept the
    // MediaBrowser Authorization scheme, so it is the safe common denominator.
    request->setRawHeader("Authorization",
        m_token.isEmpty() ? scheme : scheme + ", Token=" + m_token.toUtf8());
}

static QString networkError(QNetworkReply *reply)
{
    if (reply->error() == QNetworkReply::SslHandshakeFailedError)
        return JellyfinClient::tr("Connexion TLS impossible. Vérifiez le certificat du serveur.");
    return JellyfinClient::tr("Erreur réseau (code %1).").arg(int(reply->error()));
}

// v12 servers may answer in camelCase: look up keys case-insensitively
QJsonValue JellyfinClient::jsonValue(const QJsonObject &obj, const QString &key)
{
    QJsonObject::const_iterator it = obj.constFind(key);
    if (it != obj.constEnd())
        return it.value();
    for (it = obj.constBegin(); it != obj.constEnd(); ++it) {
        if (it.key().compare(key, Qt::CaseInsensitive) == 0)
            return it.value();
    }
    return QJsonValue();
}

void JellyfinClient::login(const QString &serverUrl, const QString &username,
                           const QString &password)
{
    if (busy() || connected())
        return;
    QString base = serverUrl.trimmed();
    while (base.endsWith('/'))
        base.chop(1);
    if (!base.contains("://"))
        base = QStringLiteral("http://") + base;

    setBusy(true);
    setError(QString());

    QNetworkRequest request(QUrl(base + "/Users/AuthenticateByName"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    applyAuth(&request);

    QJsonObject body;
    body["Username"] = username.trimmed();
    body["Pw"] = password;

    QNetworkReply *reply = m_nam.post(request, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply, base, username]() {
        reply->deleteLater();
        setBusy(false);

        const QByteArray response = reply->readAll();
        const int httpStatus =
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        if (reply->error() != QNetworkReply::NoError) {
            qWarning("JellyMusic login failed (http %d)", httpStatus);
            if (httpStatus == 401)
                setError(tr("Identifiants refusés par le serveur Jellyfin."));
            else
                setError(networkError(reply));
            return;
        }

        const QJsonObject doc = QJsonDocument::fromJson(response).object();
        const QJsonObject user = jsonValue(doc, "User").toObject();
        const QString token = jsonValue(doc, "AccessToken").toString();
        if (token.isEmpty() || jsonValue(user, "Id").toString().isEmpty()) {

            setError(tr("Réponse inattendue du serveur Jellyfin."));
            return;
        }
        qInfo("JellyMusic login OK on %s as %s", qPrintable(base), qPrintable(username));

        m_serverUrl = base;
        m_username = username.trimmed();
        m_token = token;
        m_userId = jsonValue(user, "Id").toString();
        m_authIsKey = false;

        QJsonObject session;
        session["serverUrl"] = m_serverUrl;
        session["username"] = m_username;
        session["token"] = m_token;
        session["userId"] = m_userId;
        session["authIsKey"] = false;
        session["musicLibraryId"] = m_musicLibraryId;
        session["musicLibraryName"] = m_musicLibraryName;
        writeSession(session);

        emit serverUrlChanged();
        emit usernameChanged();
        emit connectedChanged();
        if (m_musicLibraryId.isEmpty())
            loadLibraries();
    });
}

void JellyfinClient::cancel(Action action)
{
    if (QNetworkReply *reply = m_pending.take(action)) {
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void JellyfinClient::resetLibrary()
{
    for (int action : m_pending.keys())
        cancel(static_cast<Action>(action));
    ++m_session;
    m_recent.clear();
    m_playlists.clear();
    m_lyrics.clear();
    emit recentChanged();
    emit playlistsChanged();
    emit lyricsChanged();
    m_trackQuery.clear();
    m_pageStart = 0;
    m_artists.clear();
    m_artistsModel.reset();
    m_genres.clear();
    m_albums.clear();
    m_albumsModel.reset();
    m_tracks.clear();
    m_tracksModel.reset();
    m_searchResults.clear();
    emit artistsChanged();
    emit genresChanged();
    emit albumsChanged();
    emit tracksChanged();
    emit searchResultsChanged();
    setBusy(false);
    setError(QString());
}

void JellyfinClient::logout()
{
    if (!connected())
        return;
    m_token.clear();
    m_userId.clear();
    m_authIsKey = false;
    clearSession();
    m_musicLibraryId.clear();
    m_musicLibraryName.clear();
    m_libraries.clear();
    m_nam.clearAccessCache();
    resetLibrary();
    emit librariesChanged();
    emit musicLibraryChanged();
    emit connectedChanged();
}

// Connect directly with a Jellyfin API key (no username/password exchange).
// Jellyfin 12 has no /Users/MainUser: the user list comes from /Users and the
// first user is used (all users see the same music library here). Older
// servers fall back to /Users/MainUser?api_key=.
void JellyfinClient::loginWithKey(const QString &serverUrl, const QString &apiKey)
{
    if (busy() || connected())
        return;
    QString base = serverUrl.trimmed();
    while (base.endsWith('/'))
        base.chop(1);
    if (!base.contains("://"))
        base = QStringLiteral("http://") + base;

    setBusy(true);
    setError(QString());

    m_username.clear();
    m_serverUrl = base;
    emit serverUrlChanged();
    emit usernameChanged();
    m_token = apiKey.trimmed();
    m_authIsKey = true;

    QNetworkRequest request(QUrl(base + "/Users"));
    applyAuth(&request);

    QNetworkReply *reply = m_nam.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        const QByteArray response = reply->readAll();
        QString userId;
        if (reply->error() == QNetworkReply::NoError) {
            const QJsonDocument doc = QJsonDocument::fromJson(response);
            const QJsonArray users = doc.isArray()
                    ? doc.array()
                    : jsonValue(doc.object(), "Items").toArray();
            for (int i = 0; i < users.size(); ++i) {
                const QString id = jsonValue(users.at(i).toObject(), "Id").toString();
                if (!id.isEmpty()) {
                    userId = id;
                    break;
                }
            }
        } else {
            qWarning("JellyMusic key login: GET /Users -> %s (http %d)",
                     qPrintable(reply->errorString()),
                     reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
        }

        if (!userId.isEmpty()) {
            finishKeyLogin(userId);
            return;
        }

        if (reply->error() != QNetworkReply::NoError
                && !reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).isValid()) {
            m_token.clear();
            m_authIsKey = false;
            setBusy(false);
            setError(networkError(reply));
            return;
        }
        // Classic Jellyfin fallback
        QNetworkRequest request2(
                QUrl(m_serverUrl + "/Users/MainUser?api_key="
                     + QString::fromUtf8(QUrl::toPercentEncoding(m_token))));
        QNetworkReply *reply2 = m_nam.get(request2);
        connect(reply2, &QNetworkReply::finished, this, [this, reply2]() {
            reply2->deleteLater();

            const QByteArray body = reply2->readAll();
            QString userId;
            if (reply2->error() == QNetworkReply::NoError)
                userId = jsonValue(QJsonDocument::fromJson(body).object(), "Id").toString();

            if (userId.isEmpty()) {
                qWarning("JellyMusic key login: /Users and /Users/MainUser both failed");
                setBusy(false);
                m_token.clear();
                m_authIsKey = false;
                setError(reply2->error() == QNetworkReply::SslHandshakeFailedError
                         ? networkError(reply2) : tr("Clé API refusée par le serveur Jellyfin."));
                return;
            }
            finishKeyLogin(userId);
        });
    });
}

void JellyfinClient::finishKeyLogin(const QString &userId)
{
    setBusy(false);
    m_userId = userId;
    qInfo("JellyMusic key login OK on %s (user %s)",
          qPrintable(m_serverUrl), qPrintable(userId));

    QJsonObject session;
    session["serverUrl"] = m_serverUrl;
    session["username"] = QString();
    session["token"] = m_token;
    session["userId"] = m_userId;
    session["authIsKey"] = true;
    session["musicLibraryId"] = m_musicLibraryId;
    session["musicLibraryName"] = m_musicLibraryName;
    writeSession(session);
    emit usernameChanged();
    emit connectedChanged();
    if (m_musicLibraryId.isEmpty())
        loadLibraries();
}

void JellyfinClient::get(const QString &path, Action action)
{
    if (!connected()) {
        setError(tr("Non connecté à Jellyfin."));
        return;
    }
    if (action != Recent && action != Lyrics) {
        setBusy(true);
        setError(QString());
    }
    cancel(action);
    if (action == Artists || action == Albums)
        m_pages[action] = path.section("&StartIndex=", 0, 0);

    QString fullPath = path;
    if (m_authIsKey) {
        fullPath += QString(path.contains('?') ? "&" : "?")
                    + "api_key=" + QString::fromUtf8(QUrl::toPercentEncoding(m_token));
    }

    QNetworkRequest request(QUrl(m_serverUrl + fullPath));
    applyAuth(&request);

    QNetworkReply *reply = m_nam.get(request);
    m_pending.insert(action, reply);
    connect(reply, &QNetworkReply::finished, this, [this, reply, action]() {
        m_pending.remove(action);
        handleFinished(reply, action);
    });
}

void JellyfinClient::handleFinished(QNetworkReply *reply, Action action)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        if (action == Lyrics || action == Recent) {
            setBusy(false);
            return;
        }
        setBusy(false);
        const int httpStatus =
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        qWarning("JellyMusic request failed (action %d, http %d)", int(action), httpStatus);
        if (action == Genres && !m_genresRetried && httpStatus != 401 && httpStatus > 0) {
            // Jellyfin 12 serves /Genres, classic servers /Music/Genres
            m_genresRetried = true;
            get("/Music/Genres", Genres);
            return;
        }
        if (httpStatus == 401) {
            // Stored token no longer valid: ask for a new login
            logout();
            setError(tr("Session expirée : reconnectez-vous."));
        } else {
            setError(networkError(reply));
        }
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());

    if (action == Lyrics) {
        const auto lines = jsonValue(doc.object(), "Lyrics").toArray();
        for (const auto &line : lines) {
            const auto obj = line.toObject();
            QVariantMap row;
            row["text"] = jsonValue(obj, "Text").toString();
            row["ms"] = jsonValue(obj, "Start").toDouble(-10000) / 10000;
            m_lyrics.append(row);
        }
        setBusy(false);
        emit lyricsChanged();
        return;
    }
    if (!doc.isArray() && !jsonValue(doc.object(), "Items").isArray()) {
        setBusy(false);
        setError(tr("Réponse inattendue du serveur Jellyfin."));
        return;
    }
    switch (action) {
    case Random: {
        const auto items = doc.isArray() ? doc.array() : jsonValue(doc.object(), "Items").toArray();
        QVariantList batch;
        for (const auto &item : items)
            batch.append(trackFromItem(item.toObject(), m_serverUrl, m_token));
        setBusy(false);
        if (batch.isEmpty())
            setError(tr("Aucun morceau disponible."));
        emit batchReady(batch, m_append);
        break;
    }
    case Artists: {
        QVariantList list;
        const QJsonArray items = doc.isArray()
                ? doc.array()
                : jsonValue(doc.object(), "Items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            const QJsonObject item = items.at(i).toObject();
            QVariantMap entry;
            entry["itemId"] = jsonValue(item, "Id").toString();
            entry["name"] = jsonValue(item, "Name").toString();
            list.append(entry);
        }
        const int start = reply->url().query().section("StartIndex=", 1).section('&', 0, 0).toInt();
        if (!start) {
            m_artists.clear();
            m_artistsModel.reset();
        }
        m_artists += list;
        m_artistsModel.grow();
        if (!items.isEmpty() && m_artists.size() < jsonValue(doc.object(), "TotalRecordCount").toInt()) {
            get(m_pages.value(action) + "&StartIndex=" + QString::number(m_artists.size()), action);
            return;
        }
        setBusy(false);
        emit artistsChanged();
        break;
    }
    case Genres: {
        QVariantList list;
        const QJsonArray items = doc.isArray()
                ? doc.array()
                : jsonValue(doc.object(), "Items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            const QJsonValue &v = items.at(i);
            QVariantMap entry;
            if (v.isString()) {
                // classic servers return plain genre names
                entry["itemId"] = QString();
                entry["name"] = v.toString();
            } else {
                const QJsonObject item = v.toObject();
                entry["itemId"] = jsonValue(item, "Id").toString();
                entry["name"] = jsonValue(item, "Name").toString();
            }
            list.append(entry);
        }
        m_genres = list;
        setBusy(false);
        emit genresChanged();
        break;
    }
    case Recent:
    case Playlists:
    case Albums: {
        QVariantList list;
        const QJsonArray items = doc.isArray()
                ? doc.array()
                : jsonValue(doc.object(), "Items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            const QJsonObject item = items.at(i).toObject();
            QVariantMap entry;
            entry["itemId"] = jsonValue(item, "Id").toString();
            entry["name"] = jsonValue(item, "Name").toString();
            entry["artist"] = firstArtist(item);
            list.append(entry);
        }
        if (action == Recent || action == Playlists) {
            setBusy(false);
            if (action == Recent) {
                m_recent = list;
                emit recentChanged();
            } else {
                m_playlists = list;
                emit playlistsChanged();
            }
            break;
        }
        const int start = reply->url().query().section("StartIndex=", 1).section('&', 0, 0).toInt();
        if (!start) {
            m_albums.clear();
            m_albumsModel.reset();
        }
        m_albums += list;
        m_albumsModel.grow();
        if (!items.isEmpty() && m_albums.size() < jsonValue(doc.object(), "TotalRecordCount").toInt()) {
            get(m_pages.value(action) + "&StartIndex=" + QString::number(m_albums.size()), action);
            return;
        }
        setBusy(false);
        emit albumsChanged();
        break;
    }
    case Tracks: {
        QVariantList list;
        const QJsonArray items = doc.isArray()
                ? doc.array()
                : jsonValue(doc.object(), "Items").toArray();
        for (int i = 0; i < items.size(); ++i)
            list.append(trackFromItem(items.at(i).toObject(), m_serverUrl, m_token));

        if (m_pageStart == 0)
            m_tracks = list;
        else
            for (int i = 0; i < list.size(); ++i)
                m_tracks.append(list.at(i));

        const int total = jsonValue(doc.object(), "TotalRecordCount").toInt();
        m_pageStart += items.size();
        m_tracksModel.grow();
        emit tracksChanged();   // progressive display while the list pages in

        if (!items.isEmpty() && total > m_pageStart) {
            // Library bigger than one chunk: fetch the next page, stay busy
            get(tracksPath(m_trackQuery, m_pageStart), Tracks);
            return;
        }
        setBusy(false);
        if (m_trackPurpose == Shuffle)
            emit shuffleReady(m_tracks);
        else
            emit tracksLoaded(m_trackPurpose == WholeLibrary);
        break;
    }
    case Search: {
        QVariantList list;
        const QJsonArray items = doc.isArray()
                ? doc.array()
                : jsonValue(doc.object(), "Items").toArray();
        for (int i = 0; i < items.size(); ++i)
            list.append(trackFromItem(items.at(i).toObject(), m_serverUrl, m_token));
        m_searchResults = list;
        setBusy(false);
        emit searchResultsChanged();
        break;
    }
    case Libraries: {
        QVariantList list;
        const QJsonArray items = doc.isArray()
                ? doc.array()
                : jsonValue(doc.object(), "Items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            const QJsonObject item = items.at(i).toObject();
            if (jsonValue(item, "CollectionType").toString()
                    != QLatin1String("music"))
                continue;   // only music folders are candidates
            QVariantMap entry;
            entry["itemId"] = jsonValue(item, "Id").toString();
            entry["name"] = jsonValue(item, "Name").toString();
            list.append(entry);
        }
        m_libraries = list;
        setBusy(false);
        emit librariesChanged();
        if (m_musicLibraryId.isEmpty() && !list.isEmpty()) {
            const QVariantMap first = list.first().toMap();
            setMusicLibrary(first.value("itemId").toString(),
                            first.value("name").toString());
        }
        break;
    }
    default:
        setBusy(false);
        break;
    }
}

QString JellyfinClient::streamUrl(const QString &itemId) const
{
    return QString("%1/audio/%2/stream?static=true&api_key=%3")
            .arg(m_serverUrl, itemId, m_token);
}

// Album/artist/genre artwork; the api_key query parameter works on the
// Images route (verified on Jellyfin 12), which QML Image needs because it
// cannot send authorization headers.
QString JellyfinClient::imageUrl(const QString &itemId, int maxWidth) const
{
    return QString("%1/Items/%2/Images/Primary?api_key=%3&maxWidth=%4")
            .arg(m_serverUrl, itemId,
                 QString::fromUtf8(QUrl::toPercentEncoding(m_token)),
                 QString::number(maxWidth));
}

QVariantMap JellyfinClient::trackFromItem(const QJsonObject &item,
                                          const QString &baseUrl, const QString &token)
{
    QVariantMap track;
    const QString id = jsonValue(item, "Id").toString();
    track["trackId"] = id;
    const auto data = jsonValue(item, "UserData").toObject();
    track["favorite"] = jsonValue(data, "IsFavorite").toBool();
    track["plays"] = jsonValue(data, "PlayCount").toInt();
    track["trkTitle"] = jsonValue(item, "Name").toString();
    track["trkArtist"] = firstArtist(item);
    track["trkAlbum"] = jsonValue(item, "Album").toString();
    track["trkNumber"] = jsonValue(item, "IndexNumber").toInt();
    // Artwork of the album the track belongs to (ParentId of an audio item)
    QString imageId = jsonValue(item, "ParentId").toString();
    if (imageId.isEmpty())
        imageId = id;
    track["imageId"] = imageId;
    track["url"] = QString("%1/audio/%2/stream?static=true&api_key=%3")
                       .arg(baseUrl, id, token);
    return track;
}

QString JellyfinClient::firstArtist(const QJsonObject &item)
{
    const QJsonArray artists = jsonValue(item, "Artists").toArray();
    if (!artists.isEmpty())
        return artists.first().toString();
    return jsonValue(item, "AlbumArtist").toString();
}

void JellyfinClient::loadArtists(const QString &sortBy)
{
    get(QString("/Users/%1/Items?%2IncludeItemTypes=MusicArtist&Recursive=true"
                "&%3&Limit=500").arg(m_userId, libParam(), tracksSort(sortBy)),
        Artists);
}

void JellyfinClient::loadGenres()
{
    m_genresRetried = false;
    // /Genres alone returns server-wide genres (movies!); restrict to the
    // music library and to audio content (verified with curl on Jellyfin 12)
    get("/Genres?" + libParam() + "IncludeItemTypes=Audio", Genres);
}

void JellyfinClient::loadLibraries()
{
    get(QString("/Users/%1/Views").arg(m_userId), Libraries);
}

void JellyfinClient::setMusicLibrary(const QString &id, const QString &name)
{
    if (!connected())
        return;
    if (m_musicLibraryId == id && m_musicLibraryName == name)
        return;
    if (!m_musicLibraryId.isEmpty())
        resetLibrary();
    m_musicLibraryId = id;
    m_musicLibraryName = name;
    qInfo("JellyMusic: bibliothèque musicale = %s (%s)",
          qPrintable(name), qPrintable(id));
    QJsonObject session;
    session["serverUrl"] = m_serverUrl;
    session["username"] = m_username;
    session["token"] = m_token;
    session["userId"] = m_userId;
    session["authIsKey"] = m_authIsKey;
    session["musicLibraryId"] = m_musicLibraryId;
    session["musicLibraryName"] = m_musicLibraryName;
    writeSession(session);
    emit musicLibraryChanged();
}

QString JellyfinClient::libParam() const
{
    if (m_musicLibraryId.isEmpty())
        return QString();
    return "ParentId="
           + QString::fromUtf8(QUrl::toPercentEncoding(m_musicLibraryId)) + "&";
}

void JellyfinClient::loadAlbums(const QString &artistId, const QString &sortBy)
{
    QString path = QString("/Users/%1/Items?%2IncludeItemTypes=MusicAlbum"
                           "&Recursive=true&%3&Limit=500")
                           .arg(m_userId, libParam(), tracksSort(sortBy));
    if (!artistId.isEmpty())
        path += "&ArtistIds=" + QString::fromUtf8(QUrl::toPercentEncoding(artistId));
    get(path, Albums);
}

void JellyfinClient::loadAlbumTracks(const QString &albumId, const QString &sortBy)
{
    albumTracks(albumId, sortBy, Browse);
}

void JellyfinClient::shuffleAlbum(const QString &albumId)
{
    if (!albumId.isEmpty())
        albumTracks(albumId, QStringLiteral("SortName"), Shuffle);
}

void JellyfinClient::shuffleGenre(const QString &genreId)
{
    if (!genreId.isEmpty())
        startTracks(QString("IncludeItemTypes=Audio&Recursive=true&GenreIds=%1&%2")
                    .arg(QString::fromUtf8(QUrl::toPercentEncoding(genreId)),
                         tracksSort(QStringLiteral("SortName"))), Shuffle);
}

void JellyfinClient::albumTracks(const QString &albumId, const QString &sortBy,
                                 TrackPurpose purpose)
{
    startTracks(QString("ParentId=%1&IncludeItemTypes=Audio&%2")
                    .arg(QString::fromUtf8(QUrl::toPercentEncoding(albumId)),
                         tracksSort(sortBy)), purpose);
}

// A genre drills down to its albums (not to a loose track list). Same query
// as loadAlbums plus the GenreIds filter: Jellyfin 12 ignores Genre=<name>,
// and GenreIds=<guid> is honoured on album items too (verified with curl:
// 76 albums for "Blues" out of 2168, 2026-12-20).
void JellyfinClient::loadGenreAlbums(const QString &genreId, const QString &sortBy)
{
    QString path = QString("/Users/%1/Items?%2IncludeItemTypes=MusicAlbum"
                           "&Recursive=true&%3&Limit=500")
                       .arg(m_userId, libParam(), tracksSort(sortBy));
    if (!genreId.isEmpty())
        path += "&GenreIds=" + QString::fromUtf8(QUrl::toPercentEncoding(genreId));
    get(path, Albums);
}

void JellyfinClient::loadAllTracks(const QString &sortBy)
{
    startTracks(QString("IncludeItemTypes=Audio&Recursive=true&%1")
                    .arg(tracksSort(sortBy)), WholeLibrary);
}

// Full-text search over the library (audio items); one page is enough.
void JellyfinClient::search(const QString &term)
{
    const QString trimmed = term.trimmed();
    if (trimmed.isEmpty()) {
        cancel(Search);
        setBusy(false);
        m_searchResults.clear();
        emit searchResultsChanged();
        return;
    }
    get(QString("/Users/%1/Items?%2Recursive=true&SearchTerm=%3"
                "&IncludeItemTypes=Audio&SortBy=SortName&Limit=200")
                .arg(m_userId, libParam(),
                     QString::fromUtf8(QUrl::toPercentEncoding(trimmed))),
        Search);
}

QString JellyfinClient::tracksSort(const QString &sortBy)
{
    if (sortBy == QLatin1String("DateCreated"))
        return QStringLiteral("SortBy=DateCreated&SortOrder=Descending");
    return QStringLiteral("SortBy=SortName");
}

QString JellyfinClient::tracksPath(const QString &query, int startIndex) const
{
    // A query that already carries its own ParentId (tracks of one album)
    // must not be prefixed with the library ParentId: two ParentId parameters
    // in the same URL make Jellyfin 12 answer with the WHOLE library (14268
    // tracks instead of the album ones, verified with curl 2026-12-20).
    const QString prefix = query.startsWith(QLatin1String("ParentId="))
            ? QString() : libParam();
    if (query.startsWith("/Playlists/"))
        return query + "&Limit=500&StartIndex=" + QString::number(startIndex);
    QString path = QString("/Users/%1/Items?%2%3&Limit=500")
                       .arg(m_userId, prefix, query);
    if (startIndex > 0)
        path += QString("&StartIndex=%1").arg(startIndex);
    return path;
}

void JellyfinClient::startTracks(const QString &query, TrackPurpose purpose)
{
    m_trackPurpose = purpose;
    m_trackQuery = query;
    m_pageStart = 0;
    m_tracks.clear();
    m_tracksModel.reset();
    emit tracksChanged();
    get(tracksPath(query, 0), Tracks);
}
void JellyfinClient::loadRecent()
{
    get(QString("/Users/%1/Items?%2IncludeItemTypes=MusicAlbum&Recursive=true"
                "&SortBy=DateCreated&SortOrder=Descending&Limit=16").arg(m_userId, libParam()), Recent);
}

void JellyfinClient::randomBatch(bool append)
{
    m_append = append;
    get(QString("/Users/%1/Items?%2IncludeItemTypes=Audio&Recursive=true"
                "&SortBy=Random&Limit=50").arg(m_userId, libParam()), Random);
}

void JellyfinClient::loadPlaylists()
{
    get(QString("/Users/%1/Items?IncludeItemTypes=Playlist&Recursive=true"
                "&SortBy=SortName").arg(m_userId), Playlists);
}

void JellyfinClient::loadCollection(const QString &kind, const QString &id)
{
    if (kind == "playlist")
        startTracks(QString("/Playlists/%1/Items?UserId=%2").arg(id, m_userId));
    else {
        const QString filter = kind == "favorites" ? "Filters=IsFavorite&SortBy=SortName"
            : kind == "history" ? "Filters=IsPlayed&SortBy=DatePlayed&SortOrder=Descending"
            : "Filters=IsPlayed&SortBy=PlayCount&SortOrder=Descending";
        startTracks("IncludeItemTypes=Audio&Recursive=true&" + filter);
    }
}

void JellyfinClient::loadLyrics(const QString &id)
{
    cancel(Lyrics);
    m_lyrics.clear();
    emit lyricsChanged();
    if (!id.isEmpty())
        get("/Audio/" + id + "/Lyrics", Lyrics);
    else
        setBusy(false);
}

void JellyfinClient::favorite(const QString &id, bool enabled)
{
    updateUserItem(id, enabled, true);
}

void JellyfinClient::played(const QString &id)
{
    updateUserItem(id, true, false);
}

void JellyfinClient::updateUserItem(const QString &id, bool enabled, bool isFavorite)
{
    if (!connected() || id.isEmpty())
        return;
    const QString route = isFavorite ? "/FavoriteItems/" : "/PlayedItems/";
    QNetworkRequest req(QUrl(m_serverUrl + "/Users/" + m_userId + route + id));
    applyAuth(&req);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    auto *reply = enabled ? m_nam.post(req, QByteArray()) : m_nam.deleteResource(req);
    const int session = m_session;
    connect(reply, &QNetworkReply::finished, this, [=]() {
        reply->deleteLater();
        if (session != m_session || !isFavorite)
            return;
        if (reply->error() != QNetworkReply::NoError) {
            setError(tr("Impossible de modifier les favoris."));
            return;
        }
        for (auto list : {&m_tracks, &m_searchResults}) {
            for (int i = 0; i < list->size(); ++i) {
                auto row = list->at(i).toMap();
                if (row.value("trackId").toString() == id) {
                    row["favorite"] = enabled;
                    (*list)[i] = row;
                }
            }
        }
        m_tracksModel.reset();
        emit tracksChanged();
        emit searchResultsChanged();
        emit favoriteChanged(id, enabled);
    });
}
