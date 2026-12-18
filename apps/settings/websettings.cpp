#include "websettings.h"

#include "weblogic.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDir>
#include <QStandardPaths>
#include <QTimer>

using namespace Qt::StringLiterals;

WebSettings::WebSettings(QObject *parent)
    : QObject(parent)
{
}

QVariantList WebSettings::engines() const
{
    QVariantList list;
    for (const WebLogic::SearchEngine &engine : WebLogic::searchEngines())
        list.append(QVariantMap { { u"id"_s, engine.id }, { u"label"_s, engine.name } });
    return list;
}

QString WebSettings::searchEngine() const
{
    return WebLogic::searchEngine();
}

bool WebSettings::keepLogins() const
{
    return WebLogic::keepLogins();
}

void WebSettings::setSearchEngine(const QString &id)
{
    WebLogic::setSearchEngine(id);
    emit changed();
}

void WebSettings::setKeepLogins(bool keep)
{
    WebLogic::setKeepLogins(keep);
    emit changed();
}

// Nashi Web : organisation « Nashi », application « nashi-web », profil
// « nashi-web » (apps/web/main.cpp)
QStringList WebSettings::dataFolders()
{
    QStringList folders;
    for (const auto location : { QStandardPaths::GenericDataLocation, QStandardPaths::GenericCacheLocation }) {
        const QString base = QStandardPaths::writableLocation(location);
        if (!base.isEmpty())
            folders.append(base + u"/Nashi/nashi-web"_s);
    }
    return folders;
}

void WebSettings::clearData()
{
    auto bus = QDBusConnection::sessionBus();
    const QString name = u"org.nashi.Web"_s;
    if (bus.interface() && bus.interface()->isServiceRegistered(name)) {
        // Les pages ouvertes se ferment : le profil ne doit plus être utilisé
        bus.asyncCall(QDBusMessage::createMethodCall(name, u"/org/nashi/Web"_s, name, u"Quit"_s));
        QTimer::singleShot(1200, this, &WebSettings::removeData);
        return;
    }
    removeData();
}

void WebSettings::removeData()
{
    for (const QString &folder : dataFolders())
        QDir(folder).removeRecursively();
    emit cleared();
}
