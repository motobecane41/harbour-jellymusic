#pragma once

#include <QNetworkAccessManager>
#include <QSaveFile>
#include <QTimer>
#include <QSet>
#include <QVariantList>

class JellyfinClient;

class Downloads : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(QStringList ids READ ids NOTIFY tracksChanged)
    Q_PROPERTY(int pending READ pending NOTIFY statusChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(double bytes READ bytes NOTIFY tracksChanged)
public:
    explicit Downloads(JellyfinClient &client);
    QVariantList tracks() const { return m_tracks; }
    QStringList ids() const { return m_ids; }
    int pending() const { return m_queue.size(); }
    QString status() const;
    double bytes() const { return m_bytes; }

    Q_INVOKABLE void add(const QVariantList &tracks);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void remove(const QString &id);

signals:
    void tracksChanged();
    void statusChanged();
    void removed(const QString &url);

private:
    void restore();
    void next();
    void drain();
    void finish();
    QString path(const QString &id) const;
    void cover(const QString &image);
    QSet<QString> m_covers;
    void append(QVariantMap track, qint64 size);
    JellyfinClient &m_client;
    QNetworkAccessManager m_network;
    QNetworkReply *m_reply = nullptr;
    QTimer m_timeout;
    QSaveFile m_file;
    QString m_dir;
    QVariantList m_tracks, m_queue;
    QStringList m_ids;
    qint64 m_bytes = 0;
    QString m_message;
    int m_progress = -1;
    int m_failures = 0;
};
