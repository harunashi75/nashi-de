#include "storeservice.h"

#include "store.h"

#include <QDBusConnection>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace
{
QString json(const QVariant &value)
{
    return QString::fromUtf8(QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact));
}
}

StoreService::StoreService(Store *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
{
    connect(store, &Store::started, this, &StoreService::Started);
    connect(store, &Store::done, this, &StoreService::Done);
}

bool StoreService::registerOnBus()
{
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return true;
    if (!bus.registerService(QLatin1String(Service)))
        return false;
    bus.registerObject(QLatin1String(Path), this, QDBusConnection::ExportAllSlots | QDBusConnection::ExportScriptableSignals);
    return true;
}

void StoreService::Show(const QString &page, const QString &id, const QString &query)
{
    emit showRequested(page, id, query);
}

bool StoreService::Ready() const
{
    return m_store->ready();
}

QString StoreService::Find(const QString &query, int limit) const
{
    return json(m_store->find(query, limit > 0 ? limit : 5));
}

QString StoreService::Details(const QString &id) const
{
    return json(m_store->details(id));
}

QString StoreService::Sets() const
{
    return json(m_store->sets());
}

bool StoreService::Install(const QString &id, const QString &source)
{
    return m_store->install(id, source);
}

bool StoreService::Remove(const QString &id)
{
    return m_store->remove(id);
}

bool StoreService::Update(const QString &id)
{
    return m_store->update(id);
}

int StoreService::UpdateAll()
{
    return m_store->updateAll();
}

int StoreService::InstallSet(const QString &set)
{
    return m_store->installSet(set);
}

bool StoreService::Launch(const QString &id)
{
    return m_store->launch(id);
}

int StoreService::UpdateCount() const
{
    return m_store->updateCount();
}
