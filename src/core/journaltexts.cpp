// Ce que montre le journal, dans la langue de l'écran : qui, pourquoi, et
// la demande en quelques mots quand la ligne a été écrite dans une autre
// langue. Le fichier garde des identifiants ; le texte d'origine reste
// montré tant que la langue ne change pas (il dit plus : « J'ouvre
// Firefox. » plutôt que « Ouvrir firefox »).
#include "journal.h"

#include "actionregistry.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QLocale>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

using ActionRegistry::Value;

QString translate(const char *text)
{
    return QCoreApplication::translate("Core::Journal", text);
}

}

QString Journal::currentLanguage()
{
    return QLocale::languageToCode(QLocale().language(), QLocale::ISO639Part1);
}

QStringList Journal::describedKinds()
{
    QStringList kinds;
    for (const ActionRegistry::Action &action : ActionRegistry::all()) {
        if (action.text)
            kinds.append(action.kind);
    }
    return kinds;
}

QString Journal::describe(const QString &kind, const QString &value)
{
    const ActionRegistry::Action *found = ActionRegistry::find(kind);
    if (!found || !found->text)
        return {};
    const QString text = translate(found->text);
    switch (found->value) {
    case Value::None:
        return text;
    case Value::Text:
        // Sans la valeur, la phrase ne dit rien ; une référence interne
        // (« @previous ») non plus
        if (value.trimmed().isEmpty() || value.startsWith(u'@'))
            return {};
        return text.arg(value.simplified());
    case Value::Path: {
        // Un chemin : son nom. Un identifiant d'objet n'en est pas un
        if (!value.startsWith(u'/') && !value.startsWith(u'~'))
            return {};
        const QString name = QFileInfo(value).fileName();
        return name.isEmpty() ? QString() : text.arg(name);
    }
    }
    return {};
}

QString Journal::whoText(const Entry &entry)
{
    if (entry.who == Who::Airi)
        return tr("Airi");
    if (entry.who == Who::Core)
        return tr("Core");
    if (entry.who == Who::Program)
        return tr("un programme");
    // Le nom d'un programme, ou un fichier d'avant
    return entry.who;
}

QString Journal::whyText(const Entry &entry)
{
    static const QHash<QString, const char *> reasons {
        { Why::Asked, QT_TR_NOOP("tu l’avais demandé") },
        { Why::Harmless, QT_TR_NOOP("rien de sensible : sans te demander") },
        { Why::AllowedBefore, QT_TR_NOOP("tu l’avais autorisé pour toujours") },
        { Why::AllowedAlways, QT_TR_NOOP("tu l’as autorisé pour toujours") },
        { Why::AllowedOnce, QT_TR_NOOP("tu l’as autorisé") },
        { Why::UnknownCaller, QT_TR_NOOP("je ne sais pas qui la faisait") },
        { Why::NotAllowed, QT_TR_NOOP("tu n’avais rien autorisé") },
    };
    const auto found = reasons.constFind(entry.why);
    return found == reasons.cend() ? entry.why : tr(*found);
}

QString Journal::whatText(const Entry &entry)
{
    // Écrite dans cette langue, ou avant que la langue soit notée
    if (entry.language.isEmpty() || entry.language == currentLanguage())
        return entry.what;
    const QString request = describe(entry.kind, entry.value);
    if (request.isEmpty())
        return entry.what;
    if (!entry.refused)
        return request;
    return entry.subject.isEmpty() ? tr("a refusé une demande d’un programme inconnu : %1").arg(request)
                                   : tr("a refusé à « %1 » : %2").arg(entry.subject, request);
}

}
