#include "loginconfig.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace LoginConfig {

namespace {

constexpr qsizetype MaxWallpaperBytes = 32 * 1024 * 1024;

QString autologinFile(const Paths &paths) { return paths.directory + u"/nashi.toml"_s; }
QString greeterFile(const Paths &paths) { return paths.directory + u"/nashi-greeter.ini"_s; }

QString tomlString(QString value)
{
    value.replace(u'\\', u"\\\\"_s).replace(u'"', u"\\\""_s);
    return u'"' + value + u'"';
}

QString fromTomlString(const QString &text)
{
    if (text.size() < 2 || !text.startsWith(u'"') || !text.endsWith(u'"'))
        return {};
    QString value = text.mid(1, text.size() - 2);
    value.replace(u"\\\""_s, u"\""_s).replace(u"\\\\"_s, u"\\"_s);
    return value;
}

bool writeFile(const QString &path, const QByteArray &content)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    // Lisibles par le compte « greeter »
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    file.write(content);
    return file.commit();
}

void removeWallpapers(const Paths &paths, const QString &except)
{
    QDir dir(paths.directory);
    const QStringList files = dir.entryList({ u"nashi-wallpaper.*"_s }, QDir::Files);
    for (const QString &file : files) {
        if (file != except)
            dir.remove(file);
    }
}

}

Paths systemPaths()
{
    return {
        u"/etc/greetd"_s,
        u"/etc/passwd"_s,
        { u"/usr/local/share/wayland-sessions"_s, u"/usr/share/wayland-sessions"_s },
        QStringLiteral(NASHI_LIBEXECDIR "/nashi-greeter-session"),
    };
}

Settings read(const Paths &paths)
{
    Settings settings;

    QSettings greeter(greeterFile(paths), QSettings::IniFormat);
    settings.preselectedUser = greeter.value(u"user"_s).toString();
    settings.preselectedSession = greeter.value(u"session"_s).toString();
    settings.showClock = greeter.value(u"clock"_s, true).toBool();
    const QString copy = greeter.value(u"wallpaper"_s).toString();
    if (!copy.isEmpty() && QFileInfo(copy).fileName() == copy) {
        settings.wallpaper = paths.directory + u'/' + copy;
        settings.wallpaperName = greeter.value(u"wallpaperName"_s, copy).toString();
    }

    QFile toml(autologinFile(paths));
    if (!toml.open(QIODevice::ReadOnly))
        return settings;

    QString command;
    bool inInitial = false;
    while (!toml.atEnd()) {
        const QString line = QString::fromUtf8(toml.readLine()).trimmed();
        if (line.startsWith(u'[')) {
            inInitial = line == u"[initial_session]"_s;
            continue;
        }
        const qsizetype equals = line.indexOf(u'=');
        if (!inInitial || equals < 0 || line.startsWith(u'#'))
            continue;
        const QString key = line.left(equals).trimmed();
        const QString value = fromTomlString(line.mid(equals + 1).trimmed());
        if (key == u"user"_s)
            settings.autologinUser = value;
        else if (key == u"command"_s)
            command = value;
    }

    // La commande est celle de la session, parfois précédée de « env … »
    const auto sessions = GreeterLogic::readSessions(paths.sessionDirectories);
    for (const auto &session : sessions) {
        const QString expected = GreeterLogic::shellQuoted(session.command).join(u' ');
        if (command == expected || command.endsWith(u' ' + expected)) {
            settings.autologinSession = session.id;
            // Deux sessions de même commande : XDG_SESSION_DESKTOP tranche
            if (command.contains(u"XDG_SESSION_DESKTOP="_s + session.id + u' '))
                break;
        }
    }
    return settings;
}

QString apply(const QByteArray &request, const Paths &paths)
{
    const QJsonDocument document = QJsonDocument::fromJson(request);
    if (!document.isObject())
        return u"invalid request"_s;
    const QJsonObject object = document.object();

    QList<GreeterLogic::User> users;
    QFile passwd(paths.passwd);
    if (passwd.open(QIODevice::ReadOnly))
        users = GreeterLogic::parseUsers(passwd.readAll());
    const auto sessions = GreeterLogic::readSessions(paths.sessionDirectories);

    const auto knownUser = [&](const QString &login) {
        return std::any_of(users.begin(), users.end(), [&](const auto &user) { return user.login == login; });
    };
    const auto findSession = [&](const QString &id) {
        return std::find_if(sessions.begin(), sessions.end(), [&](const auto &session) { return session.id == id; });
    };

    const QString autologinUser = object.value(u"autologinUser"_s).toString();
    const auto autologinSession = findSession(object.value(u"autologinSession"_s).toString());
    const QString user = object.value(u"preselectedUser"_s).toString();
    const QString session = object.value(u"preselectedSession"_s).toString();

    if (!autologinUser.isEmpty() && !knownUser(autologinUser))
        return u"unknown user"_s;
    if (!autologinUser.isEmpty() && autologinSession == sessions.end())
        return u"unknown session"_s;
    if (!user.isEmpty() && !knownUser(user))
        return u"unknown user"_s;
    if (!session.isEmpty() && findSession(session) == sessions.end())
        return u"unknown session"_s;

    const Settings previous = read(paths);
    QString copy = QFileInfo(previous.wallpaper).fileName();
    QString name = previous.wallpaperName;
    QByteArray image;

    const QString wallpaper = object.value(u"wallpaper"_s).toString(u"keep"_s);
    if (wallpaper == u"default"_s) {
        copy.clear();
        name.clear();
    } else if (wallpaper == u"set"_s) {
        name = QFileInfo(object.value(u"wallpaperName"_s).toString()).fileName();
        const QString suffix = QFileInfo(name).suffix().toLower();
        if (!QStringList { u"png"_s, u"jpg"_s, u"jpeg"_s, u"webp"_s }.contains(suffix))
            return u"unsupported image"_s;
        image = QByteArray::fromBase64(object.value(u"wallpaperData"_s).toString().toLatin1());
        if (image.isEmpty() || image.size() > MaxWallpaperBytes)
            return u"unsupported image"_s;
        copy = u"nashi-wallpaper."_s + suffix;
    } else if (wallpaper != u"keep"_s) {
        return u"invalid request"_s;
    }

    if (!QDir().mkpath(paths.directory))
        return u"cannot write"_s;
    if (!image.isEmpty() && !writeFile(paths.directory + u'/' + copy, image))
        return u"cannot write"_s;

    {
        // QSettings s'occupe des échappements ; copie dans un fichier à part
        const QString draft = greeterFile(paths) + u".new"_s;
        QFile::remove(draft);
        {
            QSettings greeter(draft, QSettings::IniFormat);
            greeter.setValue(u"user"_s, user);
            greeter.setValue(u"session"_s, session);
            greeter.setValue(u"clock"_s, object.value(u"showClock"_s).toBool(true));
            greeter.setValue(u"wallpaper"_s, copy);
            greeter.setValue(u"wallpaperName"_s, name);
        }
        QFile file(draft);
        if (!file.open(QIODevice::ReadOnly))
            return u"cannot write"_s;
        const QByteArray content = file.readAll();
        file.remove();
        if (!writeFile(greeterFile(paths), content))
            return u"cannot write"_s;
    }
    removeWallpapers(paths, copy);

    if (autologinUser.isEmpty()) {
        if (QFile::exists(autologinFile(paths)) && !QFile::remove(autologinFile(paths)))
            return u"cannot write"_s;
        return {};
    }

    // greetd ne prend pas d'environnement pour initial_session
    const QStringList command = QStringList { u"env"_s }
        + GreeterLogic::shellQuoted(GreeterLogic::sessionEnvironment(*autologinSession))
        + GreeterLogic::shellQuoted(autologinSession->command);
    const QString toml = u"# Écrit par Nashi Settings (connexion automatique)\n"
                         "[general]\nservice = \"nashi-greeter\"\n\n"
                         "[terminal]\nvt = 1\n\n"
                         "[default_session]\ncommand = %1\nuser = \"greeter\"\n\n"
                         "[initial_session]\ncommand = %2\nuser = %3\n"_s
        .arg(tomlString(paths.greeterSession), tomlString(command.join(u' ')), tomlString(autologinUser));
    return writeFile(autologinFile(paths), toml.toUtf8()) ? QString() : u"cannot write"_s;
}

}
