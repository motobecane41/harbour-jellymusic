#pragma once
#include <QJsonObject>

namespace SessionStore {
QJsonObject readSession(bool &failed);
bool writeSession(const QJsonObject &session);
void clearSession();
}
