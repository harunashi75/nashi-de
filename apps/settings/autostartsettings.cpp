#include "autostartsettings.h"

#include "services/autostartrules.h"

#include <KConfig>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KService>

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
// Marque nos copies qui ne servent qu'à désactiver une entrée du système :
// les retirer suffit à la réactiver
constexpr auto DisabledCopyKey = "X-Nashi-Disabled-Copy";

// Exec d'un fichier .desktop : guillemets si besoin (spécification XDG)
QString quoteExec(const QString &path)
{
    static const QRegularExpression plain(u"^[A-Za-z0-9_/.+-]+$"_s);
    if (plain.match(path).hasMatch())
        return path;
    QString escaped = path;
    for (const QChar c : { u'\\', u'"', u'`', u'$' })
        escaped.replace(c, u"\\"_s + c);
    return u'"' + escaped + u'"';
}
}

AutostartSettings::AutostartSettings(QObject *parent)
    : QObject(parent)
{
    reload();
}

QString AutostartSettings::userDir() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/autostart"_s;
}

QString AutostartSettings::systemFile(const QString &id) const
{
    const QString own = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation);
    for (const QString &dir : dirs) {
        if (dir == own)
            continue;
        const QString path = dir + u"/autostart/"_s + id;
        if (QFileInfo(path).isFile())
            return path;
    }
    return {};
}

bool AutostartSettings::fail(const QString &message)
{
    emit failed(message);
    return false;
}

void AutostartSettings::reload()
{
    QSet<QString> seen = nashiManagedAutostartIds();
    // La méthode de saisie est lancée par KWin, comme dans la session
    const KConfig kwin(u"kwinrc"_s);
    const QString inputMethod = QFileInfo(kwin.group(u"Wayland"_s).readEntry("InputMethod", QString())).fileName();
    if (!inputMethod.isEmpty())
        seen.insert(inputMethod);

    const QString own = userDir();
    QVariantList entries;
    const QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation);
    for (const QString &configDir : dirs) {
        const QDir dir(configDir + u"/autostart"_s);
        const QFileInfoList files = dir.entryInfoList({ u"*.desktop"_s }, QDir::Files, QDir::Name);
        for (const QFileInfo &info : files) {
            const QString id = info.fileName();
            if (seen.contains(id))
                continue;
            seen.insert(id);

            const bool isUser = dir.absolutePath() == QDir(own).absolutePath();
            const KDesktopFile file(info.absoluteFilePath());
            const bool hidden = file.desktopGroup().readEntry("Hidden", false);
            const QString system = isUser ? systemFile(id) : QString();

            // Entrée du système désactivée : décrite par son fichier d'origine
            const bool disabledCopy = hidden && !system.isEmpty()
                && file.desktopGroup().readEntry(DisabledCopyKey, false);
            const KDesktopFile source(disabledCopy ? system : info.absoluteFilePath());
            const KConfigGroup group = source.desktopGroup();

            // Services sans interface (portefeuille, indexation…) : pas ici
            if (group.readEntry("NoDisplay", false) || !autostartTargetsNashi(source))
                continue;

            const QString name = source.readName();
            entries.append(QVariantMap {
                { u"id"_s, id },
                { u"name"_s, name.isEmpty() ? info.completeBaseName() : name },
                { u"comment"_s, source.readComment() },
                { u"icon"_s, source.readIcon() },
                { u"command"_s, group.readEntry("Exec", QString()) },
                { u"enabled"_s, !hidden },
                { u"removable"_s, isUser && system.isEmpty() },
            });
        }
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(entries.begin(), entries.end(), [&collator](const QVariant &a, const QVariant &b) {
        return collator.compare(a.toMap().value(u"name"_s).toString(), b.toMap().value(u"name"_s).toString()) < 0;
    });

    m_entries = entries;
    emit entriesChanged();
}

bool AutostartSettings::setEnabled(const QString &id, bool enabled)
{
    if (id.isEmpty() || id.contains(u'/'))
        return fail(tr("Entrée de démarrage inconnue."));

    const QString user = userDir() + u'/' + id;
    const QString system = systemFile(id);
    const bool hasUser = QFileInfo(user).isFile();
    if (!hasUser && system.isEmpty())
        return fail(tr("Entrée de démarrage inconnue."));

    if (enabled && hasUser && !system.isEmpty()
        && KDesktopFile(user).desktopGroup().readEntry(DisabledCopyKey, false)) {
        // Notre copie ne faisait que masquer l'entrée du système
        if (!QFile::remove(user))
            return fail(tr("Impossible de réactiver cette application."));
        reload();
        return true;
    }

    if (!hasUser) {
        // Désactiver une entrée du système : copie personnelle masquée
        QDir().mkpath(userDir());
        if (!QFile::copy(system, user))
            return fail(tr("Impossible de désactiver cette application."));
        QFile(user).setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    }

    KDesktopFile file(user);
    KConfigGroup group = file.desktopGroup();
    group.writeEntry("Hidden", !enabled);
    if (!hasUser)
        group.writeEntry(DisabledCopyKey, true);
    if (!file.sync())
        return fail(tr("Impossible d’enregistrer le réglage."));

    reload();
    return true;
}

bool AutostartSettings::addApplication(const QString &id)
{
    const KService::Ptr service = KService::serviceByStorageId(id);
    if (!service || !service->isApplication())
        return fail(tr("Application introuvable."));

    const QString storageId = service->storageId();
    const QString user = userDir() + u'/' + storageId;
    if (QFileInfo(user).isFile() || !systemFile(storageId).isEmpty())
        return setEnabled(storageId, true);

    QDir().mkpath(userDir());
    if (!QFile::copy(service->entryPath(), user))
        return fail(tr("Impossible d’ajouter cette application."));
    QFile(user).setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);

    // Une application rangée hors des menus d'un bureau resterait muette
    KDesktopFile file(user);
    KConfigGroup group = file.desktopGroup();
    group.deleteEntry("Hidden");
    group.deleteEntry("OnlyShowIn");
    group.deleteEntry("NotShowIn");
    file.sync();

    reload();
    return true;
}

bool AutostartSettings::addScript(const QUrl &script)
{
    const QFileInfo info(script.isLocalFile() ? script.toLocalFile() : script.toString());
    if (!info.isFile())
        return fail(tr("Fichier introuvable."));
    if (!info.isExecutable())
        return fail(tr("Ce fichier n’est pas exécutable : rendez-le exécutable (chmod +x), puis ajoutez-le de nouveau."));

    // Nom de fichier simple, unique dans le dossier
    QString base = info.completeBaseName().toLower();
    base.replace(QRegularExpression(u"[^a-z0-9_-]+"_s), u"-"_s);
    if (base.isEmpty())
        base = u"script"_s;
    QString id = u"nashi-script-"_s + base + u".desktop"_s;
    for (int n = 2; QFileInfo::exists(userDir() + u'/' + id); ++n)
        id = u"nashi-script-"_s + base + u'-' + QString::number(n) + u".desktop"_s;

    QDir().mkpath(userDir());
    KDesktopFile file(userDir() + u'/' + id);
    KConfigGroup group = file.desktopGroup();
    group.writeEntry("Type", u"Application"_s);
    group.writeEntry("Name", info.fileName());
    group.writeEntry("Comment", info.absoluteFilePath());
    group.writeEntry("Exec", quoteExec(info.absoluteFilePath()));
    group.writeEntry("Icon", u"application-x-shellscript"_s);
    group.writeEntry("Terminal", false);
    if (!file.sync())
        return fail(tr("Impossible d’ajouter ce script."));

    reload();
    return true;
}

bool AutostartSettings::remove(const QString &id)
{
    for (const QVariant &entry : std::as_const(m_entries)) {
        const QVariantMap map = entry.toMap();
        if (map.value(u"id"_s).toString() != id)
            continue;
        if (!map.value(u"removable"_s).toBool())
            return fail(tr("Cette application vient du système : elle peut seulement être désactivée."));
        if (!QFile::remove(userDir() + u'/' + id))
            return fail(tr("Impossible de retirer cette application."));
        reload();
        return true;
    }
    return fail(tr("Entrée de démarrage inconnue."));
}

QVariantList AutostartSettings::applications() const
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
        m_applications.append(QVariantMap {
            { u"id"_s, service->storageId() },
            { u"name"_s, service->name() },
            { u"icon"_s, service->icon() },
        });
    }
    return m_applications;
}
