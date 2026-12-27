#ifndef IMAGECACHE_H
#define IMAGECACHE_H

#include <QObject>
#include <QString>

class QNetworkReply;

// Asynchronous artwork loader with a disk cache. QML Image cannot send
// authorization headers, so artwork URLs carry the API key as a query
// parameter; downloading every cover again at each start is wasteful (a
// browse can touch hundreds of items), so the bytes are stored once under
// <AppDataLocation>/cache and reused on later starts. Qt 5.6 has no
// QQuickAsyncImageProvider, hence this hand-rolled loader instead.
class CoverLoader : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString url READ url NOTIFY urlChanged)

public:
    explicit CoverLoader(QObject *parent = nullptr);

    // Local file:// URL of the cached artwork; empty while unavailable.
    QString url() const { return m_url; }

    Q_INVOKABLE void load(const QString &url);
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void urlChanged();
    void finished();

private:
    void startDownload(const QString &url);

    QString m_url;
    QString m_pendingUrl;
};

#endif // IMAGECACHE_H