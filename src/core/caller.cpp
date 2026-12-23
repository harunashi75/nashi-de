#include "caller.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Ces programmes exécutent un script : c'est lui qu'on identifie
bool isInterpreter(const QString &name)
{
    static const QRegularExpression pattern(
        u"^(python[0-9.]*|perl[0-9.]*|ruby[0-9.]*|node|nodejs|deno|bun|bash|sh|dash|zsh|fish|ksh|"
        "lua[0-9.]*|luajit|php[0-9.]*|gjs|java|qml|tclsh[0-9.]*|wish[0-9.]*)$"_s);
    return pattern.match(name).hasMatch();
}

QString readLink(const QString &path)
{
    QString target = QFile::symLinkTarget(path);
    // L'exécutable a été remplacé (mise à jour) pendant que le programme tourne
    if (target.endsWith(" (deleted)"_L1))
        target.chop(10);
    return target;
}

}

Caller Caller::fromProcess(qint64 pid, const QString &root)
{
    Caller caller;
    if (pid <= 0)
        return caller;
    const QString base = u"%1/%2"_s.arg(root, QString::number(pid));
    const QString executable = readLink(base + u"/exe"_s);
    if (executable.isEmpty())
        return caller;
    caller.program = executable;
    caller.name = QFileInfo(executable).fileName();
    if (!isInterpreter(caller.name))
        return caller;

    // Tant qu'aucun fichier de script n'est trouvé
    caller.lasting = false;
    // Le script : le premier argument qui n'est pas une option
    QFile file(base + u"/cmdline"_s);
    if (!file.open(QIODevice::ReadOnly))
        return caller;
    const QList<QByteArray> arguments = file.readAll().split('\0');
    for (qsizetype at = 1; at < arguments.size(); ++at) {
        const QString argument = QString::fromLocal8Bit(arguments.at(at));
        if (argument.isEmpty())
            break;
        // python -m module, python -c "code" : le module, ou du code sans fichier
        if (argument == "-m"_L1 && at + 1 < arguments.size()) {
            const QString module = QString::fromLocal8Bit(arguments.at(at + 1));
            caller.program = executable + u" -m "_s + module;
            caller.name = module;
            return caller;
        }
        // Aussi « bash -lc », « perl -ne »
        static const QRegularExpression inlineCode(u"^(-[A-Za-z]*[ce]|--eval(=.*)?|--print(=.*)?)$"_s,
                                                   QRegularExpression::DotMatchesEverythingOption);
        if (inlineCode.match(argument).hasMatch()) {
            caller.program = executable + u' ' + argument.section(u'=', 0, 0);
            return caller;
        }
        if (argument.startsWith(u'-'))
            continue;
        QString script = argument;
        if (QFileInfo(script).isRelative())
            script = QDir(readLink(base + u"/cwd"_s)).absoluteFilePath(script);
        caller.program = QDir::cleanPath(script);
        caller.name = QFileInfo(script).fileName();
        caller.lasting = QFileInfo(caller.program).isFile();
        return caller;
    }
    return caller;
}

Caller Caller::fromBus(const QDBusConnection &bus, const QString &service)
{
    if (!bus.interface())
        return {};
    const auto pid = bus.interface()->servicePid(service);
    return pid.isValid() ? fromProcess(pid.value()) : Caller();
}

bool Caller::isOneOf(const QStringList &executables) const
{
    if (program.isEmpty())
        return false;
    for (const QString &executable : executables) {
        if (executable.isEmpty())
            continue;
        const QString real = QFileInfo(executable).canonicalFilePath();
        if (program == executable || (!real.isEmpty() && program == real))
            return true;
    }
    return false;
}

}
