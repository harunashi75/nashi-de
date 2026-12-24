#include "storeservice.h"

#include "caller.h"
#include "store.h"
#include "storelogic.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <utility>

using namespace Qt::StringLiterals;

namespace
{
QString json(const QVariant &value)
{
    return QString::fromUtf8(QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact));
}
}

StoreService::StoreService(Store *store, const QStringList &trusted, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_trusted(trusted)
{
    connect(store, &Store::started, this, &StoreService::Started);
    connect(store, &Store::done, this, &StoreService::Done);
    connect(store, &Store::changed, this, [this] {
        if (!m_store->ready() || m_pending.isEmpty())
            return;
        QList<Pending> waiting;
        const QList<Pending> pending = std::exchange(m_pending, {});
        for (const Pending &item : pending) {
            if (item.checked && m_store->checking())
                waiting.append(item);
            else
                QDBusConnection::sessionBus().send(item.message.createReply(item.answer()));
        }
        m_pending += waiting;
    });
    connect(store, &Store::aurSearchDone, this, [this] {
        const QList<AurPending> pending = m_aurPending;
        for (const AurPending &item : pending) {
            if (m_store->aurSearched(item.query))
                answerAur(item);
        }
    });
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

bool StoreService::callerMayAct()
{
    if (!calledFromDBus())
        return true;
    const Core::Caller caller = Core::Caller::fromBus(connection(), message().service());
    if (caller.isOneOf(m_trusted))
        return true;
    qWarning().noquote() << "Store :" << message().member() << "refusé à" << (caller.known() ? caller.program : message().service());
    sendErrorReply(QDBusError::AccessDenied, u"Reserved for Nashi: use org.nashi.Core"_s);
    return false;
}

void StoreService::Show(const QString &page, const QString &id, const QString &query)
{
    emit showRequested(page, id, query);
}

bool StoreService::Ready() const
{
    return m_store->ready();
}

QString StoreService::whenReady(std::function<QString()> answer, bool checked)
{
    if ((!m_store->ready() || (checked && m_store->checking())) && calledFromDBus()) {
        setDelayedReply(true);
        m_pending.append({message(), std::move(answer), checked});
        return {};
    }
    return answer();
}

QString StoreService::Find(const QString &query, int limit)
{
    return whenReady([this, query, limit] { return json(m_store->find(query, limit > 0 ? limit : 5)); });
}

QString StoreService::FindAur(const QString &query, int limit)
{
    const int wanted = limit > 0 ? limit : 4;
    // « un navigateur » est un souhait, pas un nom de paquet
    if (!StoreLogic::wishCategories(StoreLogic::bareQuery(query)).isEmpty())
        return json(QVariantList());
    m_store->searchAur(query);
    if (m_store->aurSearched(query) || !calledFromDBus())
        return json(m_store->findAur(query, wanted));
    setDelayedReply(true);
    const AurPending pending{++m_aurNext, query, wanted, message()};
    m_aurPending.append(pending);
    // L'AUR lent ou absent : ce qu'on a
    QTimer::singleShot(6000, this, [this, id = pending.id] {
        for (const AurPending &item : std::as_const(m_aurPending)) {
            if (item.id == id)
                return answerAur(item);
        }
    });
    return {};
}

void StoreService::answerAur(const AurPending &pending)
{
    for (qsizetype i = 0; i < m_aurPending.size(); ++i) {
        if (m_aurPending.at(i).id == pending.id) {
            m_aurPending.removeAt(i);
            break;
        }
    }
    QDBusConnection::sessionBus().send(pending.message.createReply(json(m_store->findAur(pending.query, pending.limit))));
}

QString StoreService::Details(const QString &id) const
{
    return json(m_store->details(id));
}

QString StoreService::Sets()
{
    return whenReady([this] { return json(m_store->sets()); });
}

bool StoreService::Install(const QString &id, const QString &source)
{
    if (!callerMayAct())
        return false;
    return m_store->install(id, source);
}

bool StoreService::Remove(const QString &id)
{
    if (!callerMayAct())
        return false;
    return m_store->remove(id);
}

bool StoreService::Update(const QString &id)
{
    if (!callerMayAct())
        return false;
    return m_store->update(id);
}

int StoreService::UpdateAll()
{
    if (!callerMayAct())
        return 0;
    return m_store->updateAll();
}

int StoreService::InstallSet(const QString &set)
{
    if (!callerMayAct())
        return 0;
    return m_store->installSet(set);
}

bool StoreService::Launch(const QString &id)
{
    if (!callerMayAct())
        return false;
    return m_store->launch(id);
}

int StoreService::UpdateCount() const
{
    return m_store->totalUpdates();
}

QString StoreService::Updates(bool refresh)
{
    if (refresh && !m_store->checking())
        m_store->checkUpdates();
    return whenReady([this] { return json(m_store->updatableApps()); }, true);
}

int StoreService::SystemUpdates() const
{
    return m_store->systemUpdates();
}

QString StoreService::startUpdate(bool everything)
{
    if (!callerMayAct())
        return {};
    // Relancé à l'instant, le Store ne sait pas encore ce qui attend
    return whenReady([this, everything] {
        if (m_store->busy())
            return u"busy"_s;
        if ((everything ? m_store->totalUpdates() : m_store->systemUpdates()) <= 0)
            return u"nothing"_s;
        return (everything ? m_store->updateEverything() : m_store->updateSystem()) ? u"started"_s : u"busy"_s;
    }, true);
}

QString StoreService::UpdateSystem()
{
    return startUpdate(false);
}

QString StoreService::UpdateEverything()
{
    return startUpdate(true);
}

QString StoreService::CheckUpdates()
{
    if (!callerMayAct())
        return {};
    // Une mise à jour en cours : rien à annoncer
    if (m_store->busy())
        return u"known"_s;
    if (!m_store->checking())
        m_store->checkUpdates();
    return whenReady([this] {
        if (!m_store->updatesKnown())
            return QString();
        emit updatesChecked();
        return u"known"_s;
    }, true);
}

void StoreService::Cancel(const QString &id)
{
    if (!callerMayAct())
        return;
    m_store->cancel(id);
}
