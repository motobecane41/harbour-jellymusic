#include "secretbackend.h"
#include <Secrets/secretmanager.h>
#include <Secrets/storesecretrequest.h>
#include <Secrets/storedsecretrequest.h>
#include <Secrets/deletesecretrequest.h>

using namespace Sailfish::Secrets;

namespace SecretBackend {
Secret::Identifier identifier(const QString &id)
{
    return Secret::Identifier("harbour-jellymusic-" + id, QString(),
                              SecretManager::DefaultStoragePluginName);
}

template<class T> bool run(SecretManager &manager, T &request)
{
    request.setManager(&manager);
    request.setUserInteractionMode(SecretManager::PreventInteraction);
    request.startRequest();
    request.waitForFinished();
    if (request.result().code() == Result::Succeeded)
        return true;
    qWarning("JellyMusic: %s failed (%d)", request.metaObject()->className(),
             int(request.result().errorCode()));
    return false;
}

QByteArray retrieve(const QString &id)
{
    SecretManager manager;
    StoredSecretRequest request;
    request.setIdentifier(identifier(id));
    return run(manager, request) ? request.secret().data() : QByteArray();
}

void discard(const QString &id)
{
    SecretManager manager;
    if (id.isEmpty())
        return;
    DeleteSecretRequest request;
    request.setIdentifier(identifier(id));
    run(manager, request);
}

bool store(const QString &id, const QByteArray &data)
{
    SecretManager manager;
    Secret secret(identifier(id));
    secret.setData(data);
    StoreSecretRequest request;
    request.setSecretStorageType(StoreSecretRequest::StandaloneDeviceLockSecret);
    request.setEncryptionPluginName(SecretManager::DefaultEncryptionPluginName);
    request.setDeviceLockUnlockSemantic(SecretManager::DeviceLockRelock);
    request.setAccessControlMode(SecretManager::OwnerOnlyMode);
    request.setSecret(secret);
    return run(manager, request);
}
}
