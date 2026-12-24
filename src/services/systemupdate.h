#pragma once

#include <KShell>

#include <QProcess>
#include <QStandardPaths>
#include <QStringList>

// Mise à jour du système dans un terminal, pour le Store quand pacman
// a une question : sudo y demande le mot de passe, et les questions de pacman (conflits,
// clés) restent à la personne devant l'écran.
namespace SystemUpdate
{
// eos-update s'il existe, sinon « sudo pacman -Syu » ; vide sans pacman
inline QStringList command()
{
    const QString eos = QStandardPaths::findExecutable(QStringLiteral("eos-update"));
    if (!eos.isEmpty())
        return { eos };
    const QString sudo = QStandardPaths::findExecutable(QStringLiteral("sudo"));
    const QString pacman = QStandardPaths::findExecutable(QStringLiteral("pacman"));
    if (sudo.isEmpty() || pacman.isEmpty())
        return {};
    return { sudo, pacman, QStringLiteral("-Syu") };
}

// Tapée dans le shell de Nashi Terminal, qui reste ouvert ensuite
inline bool start(const QString &terminal)
{
    const QStringList update = command();
    return !terminal.isEmpty() && !update.isEmpty()
        && QProcess::startDetached(terminal, { QStringLiteral("--command"), KShell::joinArgs(update) });
}
}
