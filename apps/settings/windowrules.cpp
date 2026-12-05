#include "windowrules.h"

#include <KConfigGroup>
#include <KService>
#include <KSharedConfig>

#include <QCollator>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QUuid>

namespace {

// Valeurs de « …rule » dans kwinrulesrc
constexpr int Force = 2;
constexpr int ApplyInitially = 3;
// wmclassmatch : correspondance exacte
constexpr int ExactMatch = 1;

KSharedConfig::Ptr rulesConfig()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kwinrulesrc"), KConfig::NoGlobals);
    config->reparseConfiguration();
    return config;
}

// Comportement simple : propriété, règle utilisée quand il est coché
struct Behaviour
{
    const char *option;
    QList<const char *> keys;
    int rule;
};

const QList<Behaviour> &behaviours()
{
    static const QList<Behaviour> list = {
        { "above", { "above" }, Force },
        { "maximize", { "maximizehoriz", "maximizevert" }, ApplyInitially },
        { "fullscreen", { "fullscreen" }, ApplyInitially },
        { "noborder", { "noborder" }, Force },
        { "skiptaskbar", { "skiptaskbar" }, Force },
    };
    return list;
}

} // namespace

WindowRules::WindowRules(QObject *parent)
    : QObject(parent)
{
    load();
}

QVariantList WindowRules::applications() const
{
    if (!m_applications.isEmpty())
        return m_applications;
    QList<KService::Ptr> services = KService::allServices();
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(services.begin(), services.end(), [&collator](const KService::Ptr &a, const KService::Ptr &b) {
        return collator.compare(a->name(), b->name()) < 0;
    });
    for (const KService::Ptr &service : std::as_const(services)) {
        if (!service->isApplication() || service->noDisplay() || service->exec().isEmpty())
            continue;
        // Wayland : la classe de la fenêtre est le nom du fichier .desktop
        // (StartupWMClass pour les applications X11 qui le précisent)
        QString id = service->property<QString>(QStringLiteral("StartupWMClass"));
        if (id.isEmpty())
            id = service->desktopEntryName();
        m_applications.append(QVariantMap { { QStringLiteral("id"), id }, { QStringLiteral("name"), service->name() } });
    }
    return m_applications;
}

QString WindowRules::applicationName(const QString &id) const
{
    for (const QVariant &entry : applications()) {
        const QVariantMap app = entry.toMap();
        if (app.value(QStringLiteral("id")).toString().compare(id, Qt::CaseInsensitive) == 0)
            return app.value(QStringLiteral("name")).toString();
    }
    return id;
}

void WindowRules::load()
{
    const KSharedConfig::Ptr config = rulesConfig();
    const QStringList ids = config->group(QStringLiteral("General")).readEntry("rules", QStringList());

    m_rules.clear();
    for (const QString &id : ids) {
        const KConfigGroup group = config->group(id);
        if (!group.exists())
            continue;
        const QString app = group.readEntry("wmclass", QString());
        QVariantMap rule {
            { QStringLiteral("id"), id },
            { QStringLiteral("description"), group.readEntry("Description", QString()) },
            { QStringLiteral("app"), app },
            { QStringLiteral("appName"), app.isEmpty() ? QStringLiteral("Toutes les fenêtres") : applicationName(app) },
        };
        for (const Behaviour &behaviour : behaviours()) {
            const char *key = behaviour.keys.first();
            const bool active = group.readEntry(QString::fromLatin1(key) + QStringLiteral("rule"), 0) != 0 && group.readEntry(key, false);
            rule.insert(QLatin1String(behaviour.option), active);
        }
        rule.insert(QStringLiteral("desktop"),
            group.readEntry("desktopsrule", 0) != 0 ? group.readEntry("desktops", QString()) : QString());
        m_rules.append(rule);
    }

    // Espaces de travail, pour « ouvrir sur l'espace… »
    const KSharedConfig::Ptr kwin = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    kwin->reparseConfiguration();
    const KConfigGroup desktops = kwin->group(QStringLiteral("Desktops"));
    m_desktops.clear();
    const int count = desktops.readEntry("Number", 1);
    for (int i = 1; i <= count; ++i) {
        const QString id = desktops.readEntry(QStringLiteral("Id_%1").arg(i), QString());
        if (id.isEmpty())
            continue;
        QString label = desktops.readEntry(QStringLiteral("Name_%1").arg(i), QString());
        if (label.isEmpty())
            label = QStringLiteral("Espace %1").arg(i);
        m_desktops.append(QVariantMap { { QStringLiteral("id"), id }, { QStringLiteral("label"), label } });
    }
    emit rulesChanged();
}

QString WindowRules::save(const QVariantMap &rule)
{
    const QString app = rule.value(QStringLiteral("app")).toString().trimmed();
    if (app.isEmpty())
        return {};

    KSharedConfig::Ptr config = rulesConfig();
    KConfigGroup general = config->group(QStringLiteral("General"));
    QStringList ids = general.readEntry("rules", QStringList());

    QString id = rule.value(QStringLiteral("id")).toString();
    if (id.isEmpty() || !ids.contains(id)) {
        id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        ids.append(id);
    }

    KConfigGroup group = config->group(id);
    QString description = rule.value(QStringLiteral("description")).toString();
    if (description.isEmpty())
        description = QStringLiteral("Nashi : %1").arg(applicationName(app));
    group.writeEntry("Description", description);
    group.writeEntry("wmclass", app);
    group.writeEntry("wmclassmatch", ExactMatch);
    group.writeEntry("wmclasscomplete", false);

    for (const Behaviour &behaviour : behaviours()) {
        const bool on = rule.value(QLatin1String(behaviour.option)).toBool();
        for (const char *key : behaviour.keys) {
            if (on) {
                group.writeEntry(key, true);
                group.writeEntry(QString::fromLatin1(key) + QStringLiteral("rule"), behaviour.rule);
            } else {
                group.deleteEntry(key);
                group.deleteEntry(QString::fromLatin1(key) + QStringLiteral("rule"));
            }
        }
    }
    const QString desktop = rule.value(QStringLiteral("desktop")).toString();
    if (!desktop.isEmpty()) {
        group.writeEntry("desktops", desktop);
        group.writeEntry("desktopsrule", ApplyInitially);
    } else {
        group.deleteEntry("desktops");
        group.deleteEntry("desktopsrule");
    }

    general.writeEntry("rules", ids);
    general.writeEntry("count", ids.size());
    config->sync();
    reconfigure();
    load();
    return id;
}

void WindowRules::remove(const QString &id)
{
    KSharedConfig::Ptr config = rulesConfig();
    KConfigGroup general = config->group(QStringLiteral("General"));
    QStringList ids = general.readEntry("rules", QStringList());
    if (!ids.removeAll(id))
        return;
    config->deleteGroup(id);
    general.writeEntry("rules", ids);
    general.writeEntry("count", ids.size());
    config->sync();
    reconfigure();
    load();
}

void WindowRules::reconfigure() const
{
    if (!m_applyToKWin)
        return;
    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
        QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QStringLiteral("reconfigure")));
}
