#ifndef PLAYER_H
#define PLAYER_H

#include <QMediaPlayer>
#include <QObject>
#include <QTimer>
class JellyfinClient;
class Downloads;
#include <QVariantList>

// Small audio player: playlist + play/pause, next/previous, shuffle.
class Player : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(int sleepMinutes READ sleepMinutes NOTIFY sleepChanged)
    Q_PROPERTY(int repeat READ repeat WRITE setRepeat NOTIFY repeatChanged)
    Q_PROPERTY(bool local READ local NOTIFY currentIndexChanged)
    Q_PROPERTY(bool favorite READ favorite NOTIFY favoriteChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentTitleChanged)
    Q_PROPERTY(QString currentArtist READ currentArtist NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentAlbum READ currentAlbum NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentImageId READ currentImageId NOTIFY currentIndexChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY failedChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY shuffleChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(qulonglong position READ position NOTIFY positionChanged)
    Q_PROPERTY(qulonglong duration READ duration NOTIFY durationChanged)

public:
    explicit Player(QObject *parent = nullptr);

    QString currentTitle() const;
    QString currentArtist() const;
    QString currentAlbum() const;
    QString currentImageId() const;
    void bind(JellyfinClient &client, Downloads &downloads);
    QVariantList queue() const { return m_playlist; }
    int repeat() const { return m_repeat; }
    bool local() const;
    bool favorite() const { return currentTrack().value("favorite").toBool(); }
    Q_INVOKABLE void clear();
    Q_INVOKABLE void select(int index);
    Q_INVOKABLE void enqueue(const QVariantMap &track, bool after);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void move(int index, int to);
    Q_INVOKABLE void setRepeat(int repeat);
    // -1 stops at the end of the current track, 0 disables the timer.
    int sleepMinutes() const { return m_sleepMinutes; }
    Q_INVOKABLE void setSleep(int minutes);
    Q_INVOKABLE void radio();
    Q_INVOKABLE void stop();
    void removeLocal(const QString &url);
    Q_PROPERTY(QString currentId READ currentId NOTIFY currentIndexChanged)
    QString currentId() const { return currentTrack().value("trackId").toString(); }
    bool failed() const { return m_failed; }
    bool playing() const;
    bool shuffle() const { return m_shuffle; }
    int currentIndex() const { return m_currentIndex; }
    qulonglong position() const { return m_position; }
    qulonglong duration() const { return m_duration; }

    Q_INVOKABLE void play(const QVariantList &tracks, int index);
    Q_INVOKABLE void playRandom(const QVariantList &tracks);
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 position);
    Q_INVOKABLE void setShuffle(bool shuffle);

Q_SIGNALS:
    void queueChanged();
    void favoriteChanged();
    void repeatChanged();
    void sleepChanged();
    void currentTitleChanged();
    void failedChanged();
    void playingChanged();
    void shuffleChanged();
    void currentIndexChanged();
    void positionChanged();
    void durationChanged();

private:
    QTimer m_sleep;
    int m_sleepMinutes = 0;
    void setCurrentIndex(int index, qint64 resume = 0);
    void save();
    void checkpoint();
    void restore(const Downloads &downloads);
    void reshuffle();
    JellyfinClient *m_client = nullptr;
    QString m_path;
    bool m_radio = false;
    bool m_waiting = false;
    bool m_startRadio = false;
    bool m_restored = false;
    int m_repeat = 0;
    int m_retries = 0;
    qint64 m_resume = 0;
    QTimer m_retry;
    QVariantMap currentTrack() const;

    QMediaPlayer *m_player;
    QVariantList m_playlist;
    int m_currentIndex;
    bool m_failed = false;
    bool m_shuffle;
    qulonglong m_position;
    qulonglong m_duration;
};

#endif // PLAYER_H