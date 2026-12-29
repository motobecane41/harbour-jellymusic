#include "sessionstore.h"
#include "secretbackend.h"
#include <QDir>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>


namespace {
QString sessionPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + "/session.json";
}

QJsonObject readFile()
{
    QFile file(sessionPath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}


}

namespace SessionStore {
bool writeSession(const QJsonObject &session)
{
    // A new identifier allows atomic replacement without losing a valid session.
    const QString old = readFile().value("secretId").toString();
    const QString id = QUuid::createUuid().toString().mid(1, 36);
    const QByteArray data = QJsonDocument(session).toJson(QJsonDocument::Compact);
    if (!SecretBackend::store(id, data))
        return false;

    QSaveFile file(sessionPath());
    const QByteArray ref = QJsonDocument(QJsonObject{{"secretId", id}}).toJson();
    if (SecretBackend::retrieve(id) != data ||
            !QDir().mkpath(QFileInfo(sessionPath()).absolutePath()) ||
            !file.open(QIODevice::WriteOnly) || file.write(ref) != ref.size() ||
            !file.commit()) {
        SecretBackend::discard(id);
        return false;
    }
    SecretBackend::discard(old);
    return true;
}

QJsonObject readSession(bool &failed)
{
    failed = false;
    const QJsonObject file = readFile();
    const QString id = file.value("secretId").toString();
    if (!id.isEmpty()) {
        const auto session = QJsonDocument::fromJson(SecretBackend::retrieve(id)).object();
        failed = session.isEmpty();
        return session;
    }
    if (!file.value("token").toString().isEmpty() && !writeSession(file))
        failed = true;
    return file;
}

void clearSession()
{
    const QString id = readFile().value("secretId").toString();
    if (QFile::exists(sessionPath()) && !QFile::remove(sessionPath()))
        qWarning("JellyMusic: cannot remove session reference");
    SecretBackend::discard(id);
}
}
