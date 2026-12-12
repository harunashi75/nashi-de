#include "intents.h"

#include <QRegularExpression>
#include <QStandardPaths>

QString proposeCommand(const QString &request)
{
    // La première expression reconnue gagne : les plus précises d'abord
    static const std::pair<const char *, const char *> intents[] = {
        {"mettre à jour|mets à jour|mise à jour|actualis|update|upgrade", "sudo pacman -Syu"},
        {"plus gros|prend de la place|biggest|largest", "du -h --max-depth=1 . | sort -hr | head -n 11"},
        {"espace|disque|place|disk|space", "df -h"},
        {"mémoire|memoire|\\bram\\b|memory", "free -h"},
        {"consomme|processeur|\\bcpu\\b|processus|process", "ps aux --sort=-%cpu | head -n 11"},
        {"adresse|\\bip\\b|réseau|reseau|network", "ip -brief address"},
        {"fichiers|liste|dossier|files|folder", "ls -lh"},
        {"où suis|ou suis|where am", "pwd"},
        {"version|noyau|kernel", "uname -r"},
    };
    const QString wanted = request.trimmed();
    if (wanted.isEmpty())
        return {};
    // Une commande écrite telle quelle reste ce qu'elle est
    if (!QStandardPaths::findExecutable(wanted.section(u' ', 0, 0)).isEmpty())
        return wanted;
    for (const auto &[pattern, command] : intents) {
        const QRegularExpression expression(QString::fromUtf8(pattern),
            QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
        if (expression.match(wanted).hasMatch())
            return QString::fromLatin1(command);
    }
    return {};
}
