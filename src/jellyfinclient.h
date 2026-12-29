#ifndef JELLYFINCLIENT_H
#define JELLYFINCLIENT_H

#include "rows.h"
#include <QHash>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>

class QNetworkReply;

// Minimal Jellyfin client: authentication + music library browsing
// (artists, albums, genres, tracks) through the REST API. Track lists are
// fetched chunk by chunk (StartIndex/Limit): the test library holds more
// than 14000 songs, far beyond a single request.
class JellyfinClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList recent READ recent NOTIFY recentChanged)
    Q_PROPERTY(QVariantList playlists READ playlists NOTIFY playlistsChanged)
    Q_PROPERTY(QVariantList lyrics READ lyrics NOTIFY lyricsChanged)
    Q_PROPERTY(QAbstractItemModel* artistsModel READ artistsModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* albumsModel READ albumsModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* tracksModel READ tracksModel CONSTANT)
    Q_PROPERTY(QString serverUrl READ serverUrl NOTIFY serverUrlChanged)
    Q_PROPERTY(QString username READ username NOTIFY usernameChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool storageFailed MEMBER m_storageFailed NOTIFY storageFailedChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QVariantList artists READ artists NOTIFY artistsChanged)
    Q_PROPERTY(QVariantList genres READ genres NOTIFY genresChanged)
    Q_PROPERTY(QVariantList albums READ albums NOTIFY albumsChanged)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
    Q_PROPERTY(QVariantList libraries READ libraries NOTIFY librariesChanged)
    Q_PROPERTY(QString musicLibraryId READ musicLibraryId NOTIFY musicLibraryChanged)
    Q_PROPERTY(QString musicLibraryName READ musicLibraryName NOTIFY musicLibraryChanged)

public:
    explicit JellyfinClient(QObject *parent = nullptr);

    QVariantList recent() const { return m_recent; }
    QVariantList playlists() const { return m_playlists; }
    QVariantList lyrics() const { return m_lyrics; }
    QAbstractItemModel *artistsModel() { return &m_artistsModel; }
    QAbstractItemModel *albumsModel() { return &m_albumsModel; }
    QAbstractItemModel *tracksModel() { return &m_tracksModel; }
    QString serverUrl() const { return m_serverUrl; }
    QString userId() const { return m_userId; }
    QString username() const { return m_username; }
    bool connected() const { return !m_token.isEmpty() && !m_userId.isEmpty(); }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    const QVariantList &artists() const { return m_artists; }
    const QVariantList &genres() const { return m_genres; }
    const QVariantList &albums() const { return m_albums; }
    const QVariantList &tracks() const { return m_tracks; }
    const QVariantList &searchResults() const { return m_searchResults; }
    const QVariantList &libraries() const { return m_libraries; }
    QString musicLibraryId() const { return m_musicLibraryId; }
    QString musicLibraryName() const { return m_musicLibraryName; }

    Q_INVOKABLE void login(const QString &serverUrl, const QString &username,
                           const QString &password);
    Q_INVOKABLE void loginWithKey(const QString &serverUrl, const QString &apiKey);
    Q_INVOKABLE void logout();
    Q_INVOKABLE void loadRecent();
    Q_INVOKABLE void loadPlaylists();
    Q_INVOKABLE void loadCollection(const QString &kind, const QString &id);
    Q_INVOKABLE void loadLyrics(const QString &id);
    Q_INVOKABLE void randomBatch(bool append);
    Q_INVOKABLE void favorite(const QString &id, bool enabled);
    void played(const QString &id);
    Q_INVOKABLE void loadArtists(const QString &sortBy = QString());
    Q_INVOKABLE void loadGenres();
    Q_INVOKABLE void loadAlbums(const QString &artistId = QString(), const QString &sortBy = QString());
    // sortBy: "SortName" (default) or "DateCreated" (most recently added).
    Q_INVOKABLE void loadAlbumTracks(const QString &albumId,
                                     const QString &sortBy = QString("SortName"));
    Q_INVOKABLE void shuffleGenre(const QString &genreId);
    Q_INVOKABLE void shuffleAlbum(const QString &albumId);
    // Albums of a genre (genres drill down to albums, not to loose tracks)
    Q_INVOKABLE void loadGenreAlbums(const QString &genreId, const QString &sortBy = QString());
    Q_INVOKABLE void loadAllTracks(const QString &sortBy = QString("SortName"));
    Q_INVOKABLE void search(const QString &term);
    Q_INVOKABLE void loadLibraries();
    Q_INVOKABLE void setMusicLibrary(const QString &id, const QString &name);
    Q_INVOKABLE QString streamUrl(const QString &itemId) const;
    Q_INVOKABLE QString imageUrl(const QString &itemId, int maxWidth) const;

Q_SIGNALS:
    void recentChanged();
    void playlistsChanged();
    void lyricsChanged();
    void serverUrlChanged();
    void usernameChanged();
    void connectedChanged();
    void busyChanged();
    void storageFailedChanged();
    void errorChanged();
    void batchReady(const QVariantList &tracks, bool append);
    void favoriteChanged(const QString &id, bool enabled);
    void artistsChanged();
    void genresChanged();
    void albumsChanged();
    void tracksChanged();       // fired per chunk while the list is paging in
    void shuffleReady(const QVariantList &tracks);
    void tracksLoaded(bool wholeLibrary);
    void searchResultsChanged();
    void librariesChanged();
    void musicLibraryChanged();

private:
    enum Action {
        Recent, Playlists, Lyrics, Random,
        Artists,
        Genres,
        Albums,
        Tracks,
        Search,
        Libraries,
    };

    void updateUserItem(const QString &id, bool enabled, bool favorite);
    bool m_append = false;
    int m_session = 0;
    QHash<int, QString> m_pages;
    void setError(const QString &text);
    void setBusy(bool busy);
    // Standard MediaBrowser Authorization header (Jellyfin 12 rejects the
    // legacy X-Emby-Authorization one; see DEVELOPMENT.md).
    void applyAuth(QNetworkRequest *request);
    void finishKeyLogin(const QString &userId);
    void cancel(Action action);
    void resetLibrary();
    // v12 servers may answer in camelCase: look up keys case-insensitively
    static QJsonValue jsonValue(const QJsonObject &obj, const QString &key);
    void get(const QString &path, Action action);
    void handleFinished(QNetworkReply *reply, Action action);
    // "ParentId=<lib>&" prefix scoping queries to the selected music library
    QString libParam() const;
    // Paginated track loading: reset the list and fetch the first chunk;
    // handleFinished() chains the following ones until TotalRecordCount.
    enum TrackPurpose { Browse, WholeLibrary, Shuffle };
    void startTracks(const QString &query, TrackPurpose purpose = Browse);
    void albumTracks(const QString &albumId, const QString &sortBy, TrackPurpose purpose);
    QString tracksPath(const QString &query, int startIndex) const;
    static QString tracksSort(const QString &sortBy);
    static QVariantMap trackFromItem(const QJsonObject &item,
                                    const QString &baseUrl, const QString &token);
    static QString firstArtist(const QJsonObject &item);

    QNetworkAccessManager m_nam;
    QVariantList m_recent;
    QVariantList m_playlists;
    QVariantList m_lyrics;
    QString m_serverUrl;
    QString m_username;
    void saveSession(const QJsonObject &session);
    bool m_storageFailed = false;
    QString m_token;
    QString m_userId;
    bool m_authIsKey;
    bool m_busy;
    bool m_genresRetried;
    QString m_error;
    QHash<int, QNetworkReply *> m_pending;
    TrackPurpose m_trackPurpose = Browse;
    QString m_trackQuery;   // current track list query (for pagination)
    int m_pageStart;        // items already fetched in the current list
    QVariantList m_artists;
    QVariantList m_genres;
    QVariantList m_albums;
    QVariantList m_tracks;
    QVariantList m_searchResults;
    QVariantList m_libraries;
    Rows m_artistsModel{m_artists};
    Rows m_albumsModel{m_albums};
    Rows m_tracksModel{m_tracks};
    QString m_musicLibraryId;
    QString m_musicLibraryName;
};

#endif // JELLYFINCLIENT_H