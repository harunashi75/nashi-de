#include "memorysettings.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

MemorySettings::MemorySettings(const QString &path, QObject *parent)
    : QObject(parent)
    , m_path(path)
{
    // Le fichier est remplacé à chaque écriture : on regarde son dossier
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    m_watcher.addPath(QFileInfo(m_path).absolutePath());
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &MemorySettings::reload);
    reload();
}

QString MemorySettings::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/nashi/memory.json"_s;
}

QVariantList MemorySettings::durations() const
{
    return {
        QVariantMap { { u"id"_s, u"7"_s }, { u"label"_s, tr("Une semaine") } },
        QVariantMap { { u"id"_s, u"30"_s }, { u"label"_s, tr("Un mois") } },
        QVariantMap { { u"id"_s, u"90"_s }, { u"label"_s, tr("Trois mois") } },
        QVariantMap { { u"id"_s, u"365"_s }, { u"label"_s, tr("Un an") } },
    };
}

QString MemorySettings::since() const
{
    return m_oldest.isValid() ? QLocale().toString(m_oldest.date(), u"d MMMM yyyy"_s) : QString();
}

void MemorySettings::reload()
{
    QFile file(m_path);
    QJsonObject root;
    if (file.open(QIODevice::ReadOnly))
        root = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonArray entries = root.value(u"entries"_s).toArray();
    QDateTime oldest;
    for (const QJsonValue &value : entries) {
        const QDateTime first = QDateTime::fromString(value.toObject().value(u"first"_s).toString(), Qt::ISODate);
        if (first.isValid() && (!oldest.isValid() || first < oldest))
            oldest = first;
    }
    const int keep = root.value(u"keepDays"_s).toInt(90);
    const bool paused = root.value(u"paused"_s).toBool();
    if (paused == m_paused && keep == m_keepDays && entries.size() == m_count && oldest == m_oldest)
        return;
    m_paused = paused;
    m_keepDays = keep;
    m_count = int(entries.size());
    m_oldest = oldest;
    emit changed();
}

void MemorySettings::ask(const QString &kind, const QString &value, std::function<void()> done)
{
    auto message = QDBusMessage::createMethodCall(u"org.nashi.Core"_s, u"/org/nashi/Core"_s, u"org.nashi.Core"_s, u"Run"_s);
    // Le geste est déjà le oui : Réglages est un composant de Nashi
    message << kind << value << false << true;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, 10000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, done] {
        watcher->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        QString error;
        if (reply.isError())
            error = tr("Le bureau Nashi ne répond pas : la mémoire vit dans sa session.");
        else if (reply.value().value(u"failed"_s).toBool() || reply.value().value(u"denied"_s).toBool())
            error = reply.value().value(u"message"_s).toString();
        if (error != m_error) {
            m_error = error;
            emit errorChanged();
        }
        reload();
        if (error.isEmpty() && done)
            done();
    });
}

void MemorySettings::setPaused(bool paused)
{
    ask(paused ? u"memory.pause"_s : u"memory.resume"_s, {});
}

void MemorySettings::setKeepDays(int days)
{
    ask(u"memory.keep"_s, QString::number(days));
}

void MemorySettings::forgetAll()
{
    ask(u"memory.forget"_s, u"tout"_s, [this] { emit forgotten(); });
}
