#include "greeterlogic.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace GreeterLogic {

QList<User> parseUsers(const QByteArray &passwd)
{
    QList<User> users;
    const QList<QByteArray> lines = passwd.split('\n');
    for (const QByteArray &line : lines) {
        const QStringList fields = QString::fromUtf8(line).split(u':');
        if (fields.size() != 7)
            continue;

        bool ok = false;
        const uint uid = fields[2].toUInt(&ok);
        if (!ok || uid < 1000 || uid > 60000)
            continue;
        const QString &shell = fields[6];
        if (shell.endsWith(u"/nologin"_s) || shell.endsWith(u"/false"_s))
            continue;

        const QString fullName = fields[4].section(u',', 0, 0).trimmed();
        users.append({ fields[0], fullName.isEmpty() ? fields[0] : fullName });
    }
    return users;
}

namespace {

// Clés de la section [Desktop Entry], sans les variantes traduites
QHash<QString, QString> desktopEntry(const QString &path)
{
    QHash<QString, QString> keys;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return keys;

    bool inEntry = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(u'[')) {
            inEntry = line == u"[Desktop Entry]"_s;
            continue;
        }
        const int equals = line.indexOf(u'=');
        if (inEntry && equals > 0 && !line.startsWith(u'#'))
            keys.insert(line.left(equals).trimmed(), line.mid(equals + 1).trimmed());
    }
    return keys;
}

bool programExists(const QString &program)
{
    if (program.startsWith(u'/'))
        return QFile::exists(program);
    return !QStandardPaths::findExecutable(program).isEmpty();
}

}

QList<Session> readSessions(const QStringList &directories)
{
    QList<Session> sessions;
    QSet<QString> seen;
    for (const QString &directory : directories) {
        const QStringList files = QDir(directory).entryList({ u"*.desktop"_s }, QDir::Files, QDir::Name);
        for (const QString &file : files) {
            const QString id = file.chopped(8);
            if (seen.contains(id))
                continue;
            seen.insert(id);

            const auto keys = desktopEntry(directory + u'/' + file);
            if (keys.value(u"Hidden"_s) == u"true"_s || keys.value(u"NoDisplay"_s) == u"true"_s)
                continue;
            const QString tryExec = keys.value(u"TryExec"_s);
            if (!tryExec.isEmpty() && !programExists(tryExec))
                continue;

            QStringList command = QProcess::splitCommand(keys.value(u"Exec"_s));
            command.removeIf([](const QString &arg) { return arg.size() == 2 && arg.startsWith(u'%'); });
            if (command.isEmpty())
                continue;

            sessions.append({ id, keys.value(u"Name"_s, id), command,
                keys.value(u"DesktopNames"_s).split(u';', Qt::SkipEmptyParts) });
        }
    }

    std::stable_partition(sessions.begin(), sessions.end(),
        [](const Session &session) { return session.id == u"nashi"_s; });
    return sessions;
}

QStringList sessionEnvironment(const Session &session)
{
    QStringList environment {
        u"XDG_SESSION_TYPE=wayland"_s,
        u"XDG_SESSION_DESKTOP="_s + session.id,
    };
    if (!session.desktops.isEmpty())
        environment << u"XDG_CURRENT_DESKTOP="_s + session.desktops.join(u':');
    return environment;
}

QStringList shellQuoted(const QStringList &command)
{
    static const QRegularExpression plain(u"^[A-Za-z0-9_@%+=:,./-]+$"_s);
    QStringList quoted;
    for (QString argument : command) {
        if (!plain.match(argument).hasMatch())
            argument = u'\'' + argument.replace(u"'"_s, u"'\\''"_s) + u'\'';
        quoted << argument;
    }
    return quoted;
}

}
