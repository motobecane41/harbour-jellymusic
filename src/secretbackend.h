#pragma once
#include <QString>

namespace SecretBackend {
bool store(const QString &id, const QByteArray &data);
QByteArray retrieve(const QString &id);
void discard(const QString &id);
}
