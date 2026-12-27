#include <QGuiApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QScopedPointer>
#include <QQuickView>
#include <QStandardPaths>
#include <QTimer>
#include <QTranslator>
#include <QtQml>

#include <sailfishapp.h>

#include "jellyfinclient.h"
#include "imagecache.h"
#include "player.h"
#include "downloads.h"

// Older releases used a different organization directory. Move only a
// single, recognizable installation, and never merge two profiles.
static void migrateAppData()
{
    const QString target = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString root = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (root.isEmpty() || target.isEmpty() || QFileInfo::exists(target))
        return;

    const QDir data(root);
    const auto organizations = data.entryList(QStringList() << "com.*",
            QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot);
    QString source;
    for (const QString &org : organizations) {
        const QDir profile(data.filePath(org + "/" + QCoreApplication::applicationName()));
        if (QFileInfo(profile.path()).isSymLink() ||
                (!profile.exists("session.json") && !profile.exists("offline")))
            continue;
        if (!source.isEmpty()) {
            qWarning("Multiple JellyMusic profiles found, skipping migration");
            return;
        }
        source = profile.path();
    }
    if (!source.isEmpty() && (!QDir().mkpath(QFileInfo(target).absolutePath()) ||
                              !QDir().rename(source, target)))
        qWarning("Could not move the existing JellyMusic profile");
}

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    // Must match OrganizationName / ApplicationName in the desktop file (Sailjail)
    app->setOrganizationName("io.github.motobecane41");
    app->setApplicationName("harbour-jellymusic");
    migrateAppData();
    QTranslator translator;
    // French is the source language. Use English for all other locales.
    if (QLocale::system().language() != QLocale::French &&
        translator.load("/usr/share/harbour-jellymusic/translations/harbour-jellymusic-en.qm"))
        app->installTranslator(&translator);

#ifdef JELLYMUSIC_DEBUG
    // Debug helper: every Qt/QML warning or error is appended to
    // <AppDataLocation>/qml-errors.log (readable over ssh on the dev phone)
    qInstallMessageHandler([](QtMsgType, const QMessageLogContext &, const QString &msg) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        QFile file(dir + "/qml-errors.log");
        if (file.open(QIODevice::Append | QIODevice::Text)) {
            file.write((msg + "\n").toUtf8());
            file.close();
        }
    });

#endif
    JellyfinClient jellyfin;
    Player player;
    Downloads downloads(jellyfin);
    QObject::connect(&downloads, &Downloads::removed, &player, &Player::removeLocal);
    QObject::connect(&jellyfin, &JellyfinClient::shuffleReady, &player, &Player::playRandom);
    player.bind(jellyfin, downloads);

    // Artwork loader used by CoverArt.qml: downloads covers through a shared
    // manager and caches them on disk (Qt 5.6 has no async image provider).
    qmlRegisterType<CoverLoader>("JellyMusic", 1, 0, "CoverLoader");

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty("jellyfin", &jellyfin);
    view->rootContext()->setContextProperty("player", &player);
    view->rootContext()->setContextProperty("downloads", &downloads);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();

#ifdef JELLYMUSIC_DEBUG
    // Debug helper: remote window capture. The phone's own screenshot stack
    // writes no file on this device, so a trigger file (<AppDataLocation>/
    // grab-request) makes the app save its window as window.png instead:
    //   ssh root@<phone> 'touch <AppDataLocation>/grab-request'
    //   scp root@<phone>:<AppDataLocation>/window.png ./shot.png
    const QString dataDir =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString grabRequest = dataDir + "/grab-request";
    const QString grabOutput = dataDir + "/window.png";
    QTimer *grabTimer = new QTimer(app.data());
    QObject::connect(grabTimer, &QTimer::timeout, [&view, grabRequest, grabOutput]() {
        if (!QFile::exists(grabRequest))
            return;
        QFile::remove(grabRequest);
        const QImage image = view->grabWindow();
        if (image.isNull()) {
            qWarning("JellyMusic: grabWindow returned a null image");
            return;
        }
        if (image.save(grabOutput))
            qInfo("JellyMusic: window grab saved to %s", qPrintable(grabOutput));
        else
            qWarning("JellyMusic: could not save window grab to %s",
                     qPrintable(grabOutput));
    });
    grabTimer->start(1000);

    // Debug helper (same spirit as grab-request): a "play-request" file makes
    // the app load the whole music library and start playing its first track,
    // so playback can be checked over ssh without touching the UI:
    //   ssh root@<phone> 'touch <AppDataLocation>/play-request'
    const QString playRequest = dataDir + "/play-request";
    bool playDone = false;
    QTimer *playTimer = new QTimer(app.data());
    QObject::connect(playTimer, &QTimer::timeout, [&, playRequest]() {
        if (playDone || !QFile::exists(playRequest))
            return;
        QFile::remove(playRequest);
        playDone = true;
        qInfo("JellyMusic: play-request: loading all tracks");
        QMetaObject::Connection *conn = new QMetaObject::Connection;
        *conn = QObject::connect(&jellyfin, &JellyfinClient::tracksLoaded,
                                 app.data(), [&, conn]() {
            QObject::disconnect(*conn);
            delete conn;
            if (jellyfin.tracks().isEmpty()) {
                qWarning("JellyMusic: play-request: no tracks loaded");
                return;
            }
            qInfo("JellyMusic: play-request: playing first of %d tracks",
                  jellyfin.tracks().size());
            player.play(jellyfin.tracks(), 0);
        });
        jellyfin.loadAllTracks();
    });
    playTimer->start(1000);
#endif

    return app->exec();
}