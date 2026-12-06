#include "loginsettings.h"

#include <KAuth/Action>
#include <KAuth/ExecuteJob>
#include <KConfig>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KUser>

#include <QCoreApplication>
#include <QDBusUnixFileDescriptor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{
const QString HelperId = u"org.kde.kcontrol.kcmplasmalogin"_s;
const QString ImagePlugin = u"org.kde.image"_s;

// Image d'origine du fond de l'écran de connexion : l'assistant n'en garde
// qu'une copie, effacée à chaque enregistrement, qu'il faut donc renvoyer
KConfigGroup rememberGroup(KConfig &config)
{
    return config.group(u"LoginScreen"_s);
}

KConfigGroup imageGroup(KConfig &config)
{
    return config.group(u"Greeter"_s).group(u"Wallpaper"_s).group(ImagePlugin).group(u"General"_s);
}

void writeOrDelete(KConfigGroup group, const char *key, const QString &value)
{
    if (value.isEmpty())
        group.deleteEntry(key);
    else
        group.writeEntry(key, value);
}

void runWithKAuth(const QString &action, const QVariantMap &args, std::function<void(const QString &)> done)
{
    KAuth::Action kauth(HelperId + u'.' + action);
    kauth.setHelperId(HelperId);
    kauth.setArguments(args);
    KAuth::ExecuteJob *job = kauth.execute();
    QObject::connect(job, &KJob::result, job, [job, done] {
        if (!job->error()) {
            done({});
            return;
        }
        const QString detail = job->errorString();
        done(detail.isEmpty() ? QCoreApplication::translate("LoginSettings", "autorisation refusée ou assistant indisponible") : detail);
    });
    job->start();
}
}

LoginSettings::LoginSettings(QObject *parent)
    : LoginSettings(u"/etc/plasmalogin.conf"_s, KUser(u"plasmalogin"_s).homeDir(), runWithKAuth, parent)
{
}

LoginSettings::LoginSettings(const QString &configFile, const QString &greeterHome, Runner runner, QObject *parent)
    : QObject(parent)
    , m_configFile(configFile)
    , m_greeterHome(greeterHome)
    , m_runner(std::move(runner))
    , m_available(!greeterHome.isEmpty())
{
    load();
}

LoginSettings::~LoginSettings() = default;

QString LoginSettings::greeterWallpaper(const QString &fileName) const
{
    return m_greeterHome + u"/wallpapers/"_s + fileName;
}

void LoginSettings::load()
{
    KConfig config(m_configFile, KConfig::SimpleConfig);
    const KConfigGroup autologin = config.group(u"Autologin"_s);
    const KConfigGroup greeter = config.group(u"Greeter"_s);

    QVariantMap settings {
        { u"autologinUser"_s, autologin.readEntry("User", QString()) },
        { u"autologinSession"_s, autologin.readEntry("Session", QString()) },
        { u"relogin"_s, autologin.readEntry("Relogin", false) },
        { u"preselectedUser"_s, greeter.readEntry("PreselectedUser", QString()) },
        { u"preselectedSession"_s, greeter.readEntry("PreselectedSession", QString()) },
        { u"showClock"_s, greeter.readEntry("ShowClock", true) },
        { u"wallpaper"_s, QString() },
        { u"wallpaperUnknown"_s, false },
        { u"otherWallpaper"_s, false },
    };

    const QString plugin = greeter.readEntry("WallpaperPluginId", ImagePlugin);
    const QString image = imageGroup(config).readEntry("Image", QString());
    if (plugin != ImagePlugin) {
        // Couleur, image du jour… : réglé dans KDE, laissé tel quel
        settings[u"otherWallpaper"_s] = true;
    } else if (!image.isEmpty()) {
        const QUrl url(image);
        const QString local = url.isLocalFile() ? url.toLocalFile() : image;
        if (local.startsWith(m_greeterHome + u"/wallpapers/"_s)) {
            KConfig nashi(u"nashisettingsrc"_s, KConfig::SimpleConfig);
            const QString source = rememberGroup(nashi).readEntry("WallpaperSource", QString());
            const bool known = QFileInfo(source).fileName() == QFileInfo(local).fileName() && QFileInfo(source).isFile();
            settings[u"wallpaper"_s] = known ? source : local;
            settings[u"wallpaperUnknown"_s] = !known;
        } else {
            settings[u"wallpaper"_s] = local;
        }
    }

    m_settings = settings;
    m_saved = settings;
    emit settingsChanged();
}

QVariantList LoginSettings::sessions() const
{
    QVariantList sessions;
    QStringList seen;
    for (const QString &kind : { u"wayland-sessions"_s, u"xsessions"_s }) {
        const QStringList dirs = QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, kind, QStandardPaths::LocateDirectory);
        for (const QString &dir : dirs) {
            const QFileInfoList files = QDir(dir).entryInfoList({ u"*.desktop"_s }, QDir::Files, QDir::Name);
            for (const QFileInfo &info : files) {
                if (seen.contains(info.fileName()))
                    continue;
                seen.append(info.fileName());
                const KDesktopFile file(info.absoluteFilePath());
                const KConfigGroup group = file.desktopGroup();
                if (group.readEntry("Hidden", false) || group.readEntry("NoDisplay", false) || !file.tryExec())
                    continue;
                QString name = file.readName();
                if (name.isEmpty())
                    name = info.completeBaseName();
                if (kind == u"xsessions"_s)
                    name += u" (X11)"_s;
                sessions.append(QVariantMap { { u"id"_s, info.fileName() }, { u"name"_s, name } });
            }
        }
    }
    return sessions;
}

void LoginSettings::set(const QString &key, const QVariant &value)
{
    if (!m_settings.contains(key) || m_settings.value(key) == value)
        return;
    m_settings[key] = value;
    if (key == u"wallpaper"_s) {
        // Une image choisie ici (ou le fond par défaut) remplace l'ancienne
        QString path = value.toString();
        if (path.startsWith(u"file://"_s))
            path = QUrl(path).toLocalFile();
        m_settings[key] = path;
        m_settings[u"wallpaperUnknown"_s] = false;
        m_settings[u"otherWallpaper"_s] = false;
    }
    if (key == u"autologinUser"_s && value.toString().isEmpty())
        m_settings[u"relogin"_s] = false;
    emit settingsChanged();
}

void LoginSettings::revert()
{
    m_settings = m_saved;
    emit settingsChanged();
}

QString LoginSettings::buildConfig(QVariantMap *wallpaperArgs, std::vector<std::unique_ptr<QFile>> *openFiles) const
{
    QTemporaryDir dir;
    if (!dir.isValid())
        return {};
    const QString path = dir.filePath(u"plasmalogin.conf"_s);
    // Les clés que Nashi ne règle pas restent telles quelles
    if (QFileInfo(m_configFile).isFile())
        QFile::copy(m_configFile, path);
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);

    {
        KConfig config(path, KConfig::SimpleConfig);
        KConfigGroup autologin = config.group(u"Autologin"_s);
        const QString user = m_settings.value(u"autologinUser"_s).toString();
        writeOrDelete(autologin, "User", user);
        writeOrDelete(autologin, "Session", user.isEmpty() ? QString() : m_settings.value(u"autologinSession"_s).toString());
        if (!user.isEmpty() && m_settings.value(u"relogin"_s).toBool())
            autologin.writeEntry("Relogin", true);
        else
            autologin.deleteEntry("Relogin");

        KConfigGroup greeter = config.group(u"Greeter"_s);
        writeOrDelete(greeter, "PreselectedUser", m_settings.value(u"preselectedUser"_s).toString());
        writeOrDelete(greeter, "PreselectedSession", m_settings.value(u"preselectedSession"_s).toString());
        if (m_settings.value(u"showClock"_s).toBool())
            greeter.deleteEntry("ShowClock");
        else
            greeter.writeEntry("ShowClock", false);

        KConfigGroup image = imageGroup(config);
        image.deleteEntry("PreviewImage");
        const QString wallpaper = m_settings.value(u"wallpaper"_s).toString();
        const bool other = m_settings.value(u"otherWallpaper"_s).toBool();
        if (!other) {
            const QFileInfo source(wallpaper);
            auto file = std::make_unique<QFile>(wallpaper);
            if (!wallpaper.isEmpty() && !m_settings.value(u"wallpaperUnknown"_s).toBool() && source.isFile()
                && file->open(QIODevice::ReadOnly)) {
                // Comme kcm_plasmalogin : le fichier passe par un descripteur,
                // l'assistant le recopie chez le compte plasmalogin
                const QString name = source.fileName();
                greeter.writeEntry("WallpaperPluginId", ImagePlugin);
                image.writeEntry("Image", QUrl::fromLocalFile(greeterWallpaper(name)).toString());
                if (wallpaperArgs) {
                    wallpaperArgs->insert(u"wallpapers"_s, QStringList { name });
                    wallpaperArgs->insert(u"_fd_"_s + name, QVariant::fromValue(QDBusUnixFileDescriptor(file->handle())));
                }
                if (openFiles)
                    openFiles->push_back(std::move(file));
            } else {
                // Fond par défaut, ou image impossible à recopier
                image.deleteEntry("Image");
                greeter.deleteEntry("WallpaperPluginId");
            }
        }
        config.sync();
    }

    QFile written(path);
    if (!written.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(written.readAll());
}

void LoginSettings::run(const QString &action, const QVariantMap &args, std::function<void()> success)
{
    m_busy = true;
    emit busyChanged();
    m_runner(action, args, [this, success](const QString &error) {
        m_busy = false;
        m_openFiles.clear();
        if (error.isEmpty())
            success();
        else
            emit failed(tr("Écran de connexion : %1.").arg(error));
        emit busyChanged();
    });
}

void LoginSettings::apply()
{
    if (m_busy)
        return;

    QVariantMap args;
    m_openFiles.clear();
    const QString config = buildConfig(&args, &m_openFiles);
    args[u"config"_s] = config;

    const QString wallpaper = m_settings.value(u"wallpaper"_s).toString();
    const bool sent = args.contains(u"wallpapers"_s);
    run(u"save"_s, args, [this, wallpaper, sent] {
        KConfig nashi(u"nashisettingsrc"_s, KConfig::SimpleConfig);
        writeOrDelete(rememberGroup(nashi), "WallpaperSource", sent ? wallpaper : QString());
        nashi.sync();
        load();
        emit applied();
    });
}

void LoginSettings::syncUserSettings()
{
    if (m_busy)
        return;

    // Mêmes fichiers que kcm_plasmalogin : thème, langue, clavier, écrans,
    // polices et lumière nocturne
    QVariantMap args;
    const auto add = [&args](const QString &name) {
        const QString path = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, name);
        QFile file(path);
        if (!path.isEmpty() && file.open(QIODevice::ReadOnly | QIODevice::Text))
            args[name] = QString::fromUtf8(file.readAll());
    };
    for (const QString &name : { u"kdeglobals"_s, u"plasmarc"_s, u"plasma-localerc"_s, u"kcminputrc"_s,
                                 u"kwinoutputconfig.json"_s, u"fontconfig/fonts.conf"_s, u"kxkbrc"_s })
        add(name);

    const KConfig kwin(u"kwinrc"_s, KConfig::SimpleConfig);
    const QMap<QString, QString> night = kwin.group(u"NightColor"_s).entryMap();
    QVariantMap nightColor;
    for (auto it = night.cbegin(); it != night.cend(); ++it)
        nightColor.insert(it.key(), it.value());
    args[u"NightColor"_s] = nightColor;
    if (!nightColor.isEmpty())
        add(u"knighttimerc"_s);

    run(u"sync"_s, args, [this] { emit synced(); });
}
