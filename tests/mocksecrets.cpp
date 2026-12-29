#include "secretbackend.h"
#include <QHash>

namespace SecretBackend {
static QHash<QString, QByteArray> secrets;
bool unavailable = false;
bool store(const QString &id, const QByteArray &data)
{
    if (unavailable)
        return false;
    secrets.insert(id, data);
    return true;
}
QByteArray retrieve(const QString &id) { return secrets.value(id); }
void discard(const QString &id) { secrets.remove(id); }
}
