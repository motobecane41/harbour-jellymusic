#include "player.h"

#include "downloads.h"
#include "jellyfinclient.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QJsonArray>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QAudio>
#include <QtGlobal>

namespace {

QVariantList shuffled(const QVariantList &list)
{
    QVariantList out = list;
    for (int i = out.size() - 1; i > 0; --i) {
        const int j = qrand() % (i + 1);
        qSwap(out[i], out[j]);
    }
    return out;
}

} // namespace

Player::Player(QObject *parent)
    : QObject(parent)
    , m_player(new QMediaPlayer(this))
    , m_currentIndex(-1)
    , m_shuffle(false)
    , m_position(0)
    , m_duration(0)
{
    qsrand(uint(QDateTime::currentMSecsSinceEpoch()));
    m_sleep.setSingleShot(true);
    connect(&m_sleep, &QTimer::timeout, this, [this]() {
        setSleep(0);
        m_retry.stop();
        if (playing())
            m_player->pause();
    });
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, [this]() {
        if (m_failed)
            setCurrentIndex(m_currentIndex, m_position);
    });
    m_player->setAudioRole(QAudio::MusicRole);
    m_player->setVolume(100);

    connect(m_player, &QMediaPlayer::stateChanged, this, [this](QMediaPlayer::State state) {
        // 0 = Stopped, 1 = Playing, 2 = Paused (logged for remote debugging)
        qInfo("JellyMusic player state: %d", static_cast<int>(state));
        emit playingChanged();
    });
    // The Sailfish multimedia backend reports playback failures through this
    // signal only; without logging it, a broken stream fails silently.
    // static_cast: &QMediaPlayer::error is ambiguous (getter error() vs signal)
    connect(m_player,
            static_cast<void (QMediaPlayer::*)(QMediaPlayer::Error)>(&QMediaPlayer::error),
            this, [this](QMediaPlayer::Error error) {
        if (error != QMediaPlayer::NoError && !m_playlist.isEmpty()) {
            qWarning("JellyMusic player error (%d)", int(error));
            if (!local() && m_retries < 2)
                m_retry.start(3000 * ++m_retries);
            m_failed = true;
            emit failedChanged();
        }
    });
    // Sailfish's QMediaPlayer still uses the old (Qt 4 style) API:
    // qint64 signals and EndOfMedia reported through mediaStatusChanged.
    connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
        if (m_restored || m_resume > 0 || m_failed)
            return;
        m_position = pos;
        emit positionChanged();
    });
    connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
        m_duration = dur;
        emit durationChanged();
    });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
        if (m_resume > 0 && (status == QMediaPlayer::LoadedMedia
                             || status == QMediaPlayer::BufferedMedia)) {
            const auto position = m_resume;
            m_resume = 0;
            m_player->setPosition(position);
        }
        if (status != QMediaPlayer::EndOfMedia || m_playlist.isEmpty() || m_failed)
            return;
        if (m_client && !local())
            m_client->played(currentId());
        if (m_sleepMinutes == -1)
            stop();
        else if (m_repeat == 1)
            select(m_currentIndex);
        else if (m_currentIndex + 1 < m_playlist.size() || m_repeat == 2)
            next();
        else
            stop();
    });
}

QVariantMap Player::currentTrack() const
{
    if (m_currentIndex < 0 || m_currentIndex >= m_playlist.size())
        return QVariantMap();
    return m_playlist.at(m_currentIndex).toMap();
}

QString Player::currentTitle() const
{
    return currentTrack().value("trkTitle").toString();
}

QString Player::currentArtist() const
{
    return currentTrack().value("trkArtist").toString();
}

QString Player::currentAlbum() const
{
    return currentTrack().value("trkAlbum").toString();
}

QString Player::currentImageId() const
{
    return currentTrack().value("imageId").toString();
}

bool Player::playing() const
{
    return m_player->state() == QMediaPlayer::PlayingState;
}

void Player::play(const QVariantList &tracks, int index)
{
    if (tracks.isEmpty() || index < 0 || index >= tracks.size())
        return;
    m_radio = m_startRadio = false;
    m_playlist = tracks;
    select(index);
    if (m_shuffle)
        reshuffle();
    emit queueChanged();
}

void Player::playRandom(const QVariantList &tracks)
{
    if (tracks.isEmpty())
        return;
    setShuffle(false);
    play(shuffled(tracks), 0);
}

void Player::removeLocal(const QString &url)
{
    for (int i = m_playlist.size() - 1; i >= 0; --i) {
        if (m_playlist.at(i).toMap().value("url").toString() != url)
            continue;
        removeAt(i);
    }
}

void Player::clear()
{
    setSleep(0);
    m_retry.stop();
    m_radio = m_startRadio = m_restored = m_waiting = false;
    m_resume = 0;
    m_playlist.clear();
    setRepeat(0);
    m_currentIndex = -1;
    m_player->stop();
    m_player->setMedia(QMediaContent());
    m_position = m_duration = 0;
    m_failed = false;
    setShuffle(false);
    emit failedChanged();
    emit positionChanged();
    emit durationChanged();
    emit currentIndexChanged();
    emit currentTitleChanged();
    emit queueChanged();
}

void Player::togglePlay()
{
    if (m_playlist.isEmpty())
        return;
    if (m_failed || m_restored) {
        m_retries = 0;
        setCurrentIndex(m_currentIndex, m_position);
    }
    else if (playing())
        m_player->pause();
    else
        m_player->play();
}

void Player::next()
{
    if (m_playlist.isEmpty())
        return;
    select((m_currentIndex + 1) % m_playlist.size());
}

void Player::previous()
{
    if (m_playlist.isEmpty())
        return;
    // Standard player behaviour: restart the track first once it has begun.
    if (m_position > 5000) {
        seek(0);
        return;
    }
    select((m_currentIndex - 1 + m_playlist.size()) % m_playlist.size());
}

void Player::seek(qint64 position)
{
    if (m_playlist.isEmpty() || position < 0)
        return;
    if (m_restored) {
        m_position = position;
        emit positionChanged();
    } else {
        m_player->setPosition(position);
    }
}

void Player::setShuffle(bool shuffle)
{
    if (m_shuffle != shuffle) {
        m_shuffle = shuffle;
        if (shuffle)
            reshuffle();
        emit shuffleChanged();
    }
}

void Player::setCurrentIndex(int index, qint64 resume)
{
    if (index < 0 || index >= m_playlist.size())
        return;
    m_retry.stop();
    if (m_sleepMinutes == -1)
        setSleep(0);
    m_restored = false;
    m_resume = resume;
    m_position = resume;
    m_duration = 0;
    emit positionChanged();
    emit durationChanged();
    if (m_failed || index == m_currentIndex) {
        m_player->setMedia(QMediaContent());
        m_failed = false;
        emit failedChanged();
    }
    m_currentIndex = index;
    emit currentIndexChanged();
    if (m_radio && m_client && !m_waiting && index + 6 >= m_playlist.size()) {
        m_waiting = true;
        m_client->randomBatch(true);
    }

    const QVariantMap track = m_playlist.at(index).toMap();
    m_player->setMedia(QUrl(track.value("url").toString()));
    m_player->play();
    emit currentTitleChanged();
}

bool Player::local() const
{
    return QUrl(currentTrack().value("url").toString()).isLocalFile();
}

void Player::setSleep(int minutes)
{
    if (minutes < -1 || minutes > 1440 || (minutes && m_playlist.isEmpty()))
        return;
    m_sleep.stop();
    m_sleepMinutes = minutes;
    if (minutes > 0)
        m_sleep.start(minutes * 60000);
    emit sleepChanged();
}

void Player::stop()
{
    setSleep(0);
    m_retry.stop();
    m_player->stop();
    m_resume = m_position = 0;
    emit positionChanged();
    checkpoint();
}

void Player::select(int index)
{
    m_startRadio = false;
    m_retries = 0;
    setCurrentIndex(index);
}

void Player::setRepeat(int repeat)
{
    if (repeat >= 0 && repeat <= 2 && repeat != m_repeat) {
        m_repeat = repeat;
        emit repeatChanged();
    }
}

void Player::reshuffle()
{
    if (m_currentIndex < 0)
        return;
    const auto current = m_playlist.takeAt(m_currentIndex);
    m_playlist = shuffled(m_playlist);
    m_playlist.prepend(current);
    m_currentIndex = 0;
    emit currentIndexChanged();
    emit queueChanged();
}

void Player::enqueue(const QVariantMap &track, bool after)
{
    if (track.value("url").toString().isEmpty())
        return;
    if (m_playlist.isEmpty()) {
        play({track}, 0);
        return;
    }
    m_playlist.insert(after ? m_currentIndex + 1 : m_playlist.size(), track);
    emit queueChanged();
}

void Player::move(int index, int to)
{
    if (index < 0 || index >= m_playlist.size() || to < 0 || to >= m_playlist.size())
        return;
    m_playlist.move(index, to);
    if (m_currentIndex == index)
        m_currentIndex = to;
    else if (index < m_currentIndex && to >= m_currentIndex)
        --m_currentIndex;
    else if (index > m_currentIndex && to <= m_currentIndex)
        ++m_currentIndex;
    emit currentIndexChanged();
    emit queueChanged();
}

void Player::removeAt(int index)
{
    if (index < 0 || index >= m_playlist.size())
        return;
    if (m_playlist.size() == 1) {
        clear();
        return;
    }
    m_playlist.removeAt(index);
    if (index == m_currentIndex) {
        const bool active = playing();
        const int nextIndex = qMin(index, m_playlist.size() - 1);
        if (active) {
            select(nextIndex);
        } else {
            m_retry.stop();
            m_restored = true;
            m_player->setMedia(QMediaContent());
            m_currentIndex = nextIndex;
            m_position = m_duration = m_resume = 0;
            m_failed = false;
            emit failedChanged();
            emit currentIndexChanged();
            emit currentTitleChanged();
            emit positionChanged();
            emit durationChanged();
        }
    } else if (index < m_currentIndex) {
        --m_currentIndex;
        emit currentIndexChanged();
    }
    emit queueChanged();
}

void Player::radio()
{
    if (!m_client)
        return;
    m_startRadio = true;
    m_client->randomBatch(false);
}

void Player::bind(JellyfinClient &client, Downloads &downloads)
{
    m_client = &client;
    connect(&client, &JellyfinClient::batchReady, this, [this](const QVariantList &batch, bool append) {
        m_waiting = false;
        if (!append) {
            if (!m_startRadio || batch.isEmpty())
                return;
            m_radio = true;
            m_playlist = batch;
            select(0);
        } else {
            if (!m_radio)
                return;
            QSet<QString> seen;
            for (const auto &row : m_playlist)
                seen.insert(row.toMap().value("trackId").toString());
            for (const auto &row : batch) {
                const auto id = row.toMap().value("trackId").toString();
                if (!seen.contains(id)) {
                    seen.insert(id);
                    m_playlist.append(row);
                }
            }
        }
        emit queueChanged();
    });
    connect(&client, &JellyfinClient::errorChanged, this, [this]() {
        if (!m_client->error().isEmpty())
            m_waiting = false;
    });
    connect(&client, &JellyfinClient::favoriteChanged, this, [this](QString id, bool enabled) {
        for (auto &row : m_playlist) {
            auto map = row.toMap();
            if (map.value("trackId") == id) {
                map["favorite"] = enabled;
                row = map;
            }
        }
        emit queueChanged();
    });
    connect(&client, &JellyfinClient::connectedChanged, this, [this, &downloads]() {
        if (m_client->connected())
            restore(downloads);
        else {
            if (!m_path.isEmpty()) {
                QFile::remove(m_path);
                QFile::remove(m_path + ".position");
            }
            m_path.clear();
            clear();
        }
    });
    connect(&client, &JellyfinClient::musicLibraryChanged, this, [this]() {
        m_radio = m_waiting = m_startRadio = false;
    });
    connect(this, &Player::queueChanged, this, &Player::save);
    connect(this, &Player::queueChanged, this, &Player::favoriteChanged);
    connect(this, &Player::currentIndexChanged, this, &Player::favoriteChanged);
    connect(this, &Player::playingChanged, this, &Player::checkpoint);
    connect(this, &Player::currentIndexChanged, this, &Player::checkpoint);
    connect(this, &Player::repeatChanged, this, &Player::checkpoint);
    connect(this, &Player::shuffleChanged, this, &Player::checkpoint);
    connect(qApp, &QCoreApplication::aboutToQuit, this, &Player::checkpoint);
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() { if (playing()) checkpoint(); });
    timer->start(15000);
    if (client.connected())
        restore(downloads);
}

void Player::save()
{
    if (m_path.isEmpty())
        return;
    if (m_playlist.isEmpty()) {
        QFile::remove(m_path);
        QFile::remove(m_path + ".position");
        return;
    }
    QVariantList rows;
    for (const auto &value : m_playlist) {
        auto row = value.toMap();
        row["local"] = QUrl(row.take("url").toString()).isLocalFile();
        rows.append(row);
    }
    QVariantMap state{{"queue", rows}};
    QSaveFile file(m_path);
    const auto json = QJsonDocument::fromVariant(state).toJson(QJsonDocument::Compact);
    if (file.open(QIODevice::WriteOnly) && file.write(json) == json.size())
        file.commit();
    checkpoint();
}

// Updating the playhead must not rewrite a large playlist every 15 seconds.
void Player::checkpoint()
{
    if (m_path.isEmpty() || m_currentIndex < 0 || m_currentIndex >= m_playlist.size())
        return;
    QVariantMap data{{"index", m_currentIndex}, {"trackId", currentId()}, {"position", m_position},
                     {"repeat", m_repeat}, {"shuffle", m_shuffle}, {"radio", m_radio}};
    QSaveFile file(m_path + ".position");
    const auto json = QJsonDocument::fromVariant(data).toJson(QJsonDocument::Compact);
    if (file.open(QIODevice::WriteOnly) && file.write(json) == json.size())
        file.commit();
}

void Player::restore(const Downloads &downloads)
{
    const auto key = QCryptographicHash::hash((m_client->serverUrl() + "\n" + m_client->userId())
                                              .toUtf8(), QCryptographicHash::Sha256).toHex();
    m_path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + "/queue-" + QString::fromLatin1(key) + ".json";
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const auto rows = QJsonDocument::fromJson(file.readAll()).object().value("queue").toArray().toVariantList();
    QFile position(m_path + ".position");
    QVariantMap state;
    if (position.open(QIODevice::ReadOnly))
        state = QJsonDocument::fromJson(position.readAll()).object().toVariantMap();
    int index = state.value("index").toInt();
    for (int i = 0; i < rows.size(); ++i) {
        auto row = rows.at(i).toMap();
        const auto id = row.value("trackId").toString();
        if (row.take("local").toBool()) {
            const int at = downloads.ids().indexOf(id);
            if (at < 0) {
                if (i < state.value("index").toInt())
                    --index;
                continue;
            }
            row = downloads.tracks().at(at).toMap();
        } else {
            row["url"] = m_client->streamUrl(id);
        }
        m_playlist.append(row);
    }
    if (m_playlist.isEmpty())
        return;
    m_currentIndex = qBound(0, index, m_playlist.size() - 1);
    m_shuffle = state.value("shuffle").toBool();
    m_radio = state.value("radio").toBool();
    m_repeat = state.value("repeat").toInt();
    m_position = currentId() == state.value("trackId") ? state.value("position").toULongLong() : 0;
    m_restored = true;
    emit currentIndexChanged();
    emit currentTitleChanged();
    emit shuffleChanged();
    emit repeatChanged();
    emit positionChanged();
    emit queueChanged();
}
