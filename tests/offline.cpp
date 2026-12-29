#include "downloads.h"
#include "player.h"
#include "jellyfinclient.h"
#include <QCoreApplication>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <QElapsedTimer>

#define CHECK(condition) do { if (!(condition)) qFatal("Failed: %s", #condition); } while (0)

#ifdef MOCK_SECRETS
namespace SecretBackend { extern bool unavailable; }
#endif
int main(int argc, char **argv)
{
    QTemporaryDir root;
    CHECK(root.isValid());
    qputenv("XDG_DATA_HOME", root.path().toUtf8());
    QCoreApplication app(argc, argv);
    QTcpServer server;
    CHECK(server.listen(QHostAddress::LocalHost));
    int requests = 0;
    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        QTcpSocket *socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::readyRead, [socket, &requests]() {
            const QByteArray request = socket->readAll();
            if (!request.startsWith("GET /audio/")) {
                QByteArray payload = R"({"Items":[{"Id":"first","Name":"Title"}],"TotalRecordCount":2})";
                if (request.contains("StartIndex=1"))
                    payload.replace("first", "second");
                if (request.contains("Lyrics"))
                    payload = R"({"Lyrics":[{"Start":10000000,"Text":"Verse"}]})";
                if (request.contains("SortBy=Random"))
                    CHECK(request.contains("Limit=50"));
                socket->write("HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Type: application/json\r\nContent-Length: "
                              + QByteArray::number(payload.size()) + "\r\n\r\n" + payload);
                socket->disconnectFromHost();
                return;
            }
            ++requests;
            const QByteArray body(300000, 'a');
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n"
                          "Content-Length: 300000\r\nConnection: close\r\n\r\n");
            socket->write(request.contains("/broken/") ? body.left(100) : body);
            socket->disconnectFromHost();
        });
    });
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    CHECK(dir.startsWith(root.path()) && QDir().mkpath(dir));
    QFile session(dir + "/session.json");
    CHECK(session.open(QIODevice::WriteOnly));
    session.write(QString(R"({"serverUrl":"http://127.0.0.1:%1","userId":"a","token":"SECRET","musicLibraryId":"music"})")
                  .arg(server.serverPort()).toUtf8());
    session.close();
#ifdef MOCK_SECRETS
    SecretBackend::unavailable = true;
    {
        JellyfinClient delayed;
        CHECK(delayed.connected() && delayed.property("storageFailed").toBool());
        CHECK(session.open(QIODevice::ReadOnly));
        CHECK(session.readAll().contains("SECRET"));
        session.close();
    }
    SecretBackend::unavailable = false;
#endif
    JellyfinClient client;
    CHECK(client.connected());
    CHECK(session.open(QIODevice::ReadOnly));
    const QByteArray reference = session.readAll();
    session.close();
    CHECK(reference.contains("secretId") && !reference.contains("SECRET")
          && !reference.contains("serverUrl"));
    {
        JellyfinClient reopened;
        CHECK(reopened.connected() && reopened.serverUrl() == client.serverUrl());
    }
    Downloads downloads(client);
    const QVariantMap a{{"trackId", "a"}, {"trkTitle", "A"}, {"imageId", "art"}, {"url", "SECRET"}};
    const QVariantMap b{{"trackId", "b"}};
    const QVariantMap broken{{"trackId", "broken"}};
    QObject::connect(&downloads, &Downloads::statusChanged, [&]() {
        if (!downloads.pending())
            app.quit();
    });
    QTimer::singleShot(10000, &app, &QCoreApplication::quit);
    downloads.add({a, a, broken, b});
    app.exec();
    CHECK(requests == 3 && downloads.pending() == 0 && downloads.bytes() == 600000);
    CHECK(downloads.ids() == (QStringList() << "a" << "b"));
    downloads.add({a});
    CHECK(!downloads.pending());
    downloads.add({broken});
    downloads.cancel();
    CHECK(!downloads.pending());
    client.loadArtists();
    client.loadAlbums();
    client.loadCollection("playlist", "mylist");
    client.loadLyrics("first");
    client.loadRecent();
    client.loadPlaylists();
    bool batch = false;
    QObject::connect(&client, &JellyfinClient::batchReady, [&](QVariantList tracks, bool append) {
        batch = tracks.size() == 1 && !append;
    });
    client.randomBatch(false);
    QElapsedTimer elapsed;
    elapsed.start();
    while ((client.busy() || client.lyrics().isEmpty() || client.recent().isEmpty()) && elapsed.elapsed() < 5000)
        app.processEvents(QEventLoop::WaitForMoreEvents, 100);
    CHECK(batch && client.artistsModel()->rowCount() == 2 && client.albumsModel()->rowCount() == 2);
    CHECK(client.tracksModel()->rowCount() == 2 && client.playlists().size() == 1);
    CHECK(client.tracks().last().toMap().value("trackId") == "second");
    CHECK(client.lyrics().first().toMap().value("ms").toInt() == 1000);
    bool favorite = false;
    QObject::connect(&client, &JellyfinClient::favoriteChanged, [&](QString, bool value) { favorite = value; });
    client.favorite("first", true);
    while (!favorite && elapsed.elapsed() < 5000)
        app.processEvents(QEventLoop::WaitForMoreEvents, 100);
    CHECK(favorite && client.tracks().first().toMap().value("favorite").toBool());
    server.close();
    Downloads restored(client);
    CHECK(restored.tracks().size() == 2);
    const auto artwork = restored.tracks().first().toMap().value("imageId").toString();
    CHECK(QFileInfo(QUrl(artwork).toLocalFile()).size() > 0);
    for (const auto &value : restored.tracks()) {
        const QUrl url(value.toMap().value("url").toString());
        CHECK(url.isLocalFile() && QFileInfo(url.toLocalFile()).size() == 300000);
        QFile metadata(url.toLocalFile() + ".json");
        CHECK(metadata.open(QIODevice::ReadOnly) && !metadata.readAll().contains("SECRET"));
    }
    {
        Player player;
        player.bind(client, restored);
        player.play(restored.tracks(), 0);
        const auto first = player.currentId();
        player.enqueue(client.tracks().first().toMap(), true);
        player.move(0, 2);
        CHECK(player.currentIndex() == 2 && player.currentId() == first);
        player.setShuffle(true);
        CHECK(player.currentIndex() == 0 && player.queue().size() == 3 && player.currentId() == first);
        player.setRepeat(2);
        player.stop();
    }
    {
        Player player;
        player.bind(client, restored);
        CHECK(player.queue().size() == 3 && player.local() && player.shuffle() && player.repeat() == 2);
        const QDir folder(dir);
        for (const auto &name : folder.entryList({"queue-*"}, QDir::Files)) {
            QFile saved(folder.filePath(name));
            CHECK(saved.open(QIODevice::ReadOnly));
            CHECK(!saved.readAll().contains("SECRET"));
        }
        player.seek(22000);
        player.setRepeat(1);
    }
    {
        Player player;
        player.bind(client, restored);
        CHECK(player.position() == 22000 && player.repeat() == 1);
        CHECK(player.sleepMinutes() == 0);
        player.setSleep(30);
        CHECK(player.sleepMinutes() == 30);
        player.setSleep(-1);
        CHECK(player.sleepMinutes() == -1);
        auto *media = player.findChild<QMediaPlayer *>();
        CHECK(media);
        const int before = player.currentIndex();
        CHECK(QMetaObject::invokeMethod(media, "mediaStatusChanged", Qt::DirectConnection,
                                        Q_ARG(QMediaPlayer::MediaStatus, QMediaPlayer::EndOfMedia)));
        CHECK(player.currentIndex() == before && player.position() == 0);
        CHECK(player.sleepMinutes() == 0);
        player.setSleep(45);
        player.stop();
        CHECK(player.sleepMinutes() == 0);
        player.setSleep(15);
        player.removeAt(1);
        CHECK(player.queue().size() == 2);
        player.clear();
        CHECK(player.currentIndex() == -1 && player.sleepMinutes() == 0);
    }
    restored.remove("a");
    CHECK(restored.bytes() == 300000);
    CHECK(!QFileInfo::exists(QUrl(artwork).toLocalFile()));
    Downloads afterRemoval(client);
    CHECK(afterRemoval.ids() == (QStringList() << "b"));
    client.logout();
    CHECK(!session.exists());
    CHECK(session.open(QIODevice::WriteOnly));
    session.write(reference);
    session.close();
    JellyfinClient signedOut;
    CHECK(!signedOut.connected());
    CHECK(afterRemoval.tracks().isEmpty());
    qInfo("offline tests passed");
}
