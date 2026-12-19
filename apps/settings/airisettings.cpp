#include "airisettings.h"

#include "intentengine.h"
#include "language.h"

#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QVariantMap>

using namespace Qt::StringLiterals;

AiriSettings::AiriSettings(const QString &directory, QObject *parent)
    : QObject(parent)
    , m_store(directory)
    , m_reminders(directory)
    , m_phrases(directory + u"/learned.json"_s)
{
    // La langue de Nashi change : l'avis aussi
    connect(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed, this, &AiriSettings::changed);
    refresh();
}

QString AiriSettings::missingLexicon() const
{
    const QLocale locale;
    if (IntentEngine::hasLexicon(locale))
        return {};
    return locale.nativeLanguageName().isEmpty() ? locale.name() : locale.nativeLanguageName();
}

void AiriSettings::reload(const QString &error)
{
    m_error = error;
    if (!m_store.facts(&m_facts) && m_error.isEmpty())
        m_error = m_store.error();
    QList<Reminders::Reminder> reminders;
    if (!m_reminders.list(&reminders) && m_error.isEmpty())
        m_error = m_reminders.error();
    m_upcoming.clear();
    for (const Reminders::Reminder &reminder : std::as_const(reminders)) {
        m_upcoming.append(QVariantMap {
            { u"text"_s, reminder.text },
            { u"time"_s, QLocale().toString(reminder.when.toLocalTime(), u"dddd d MMMM, HH:mm"_s) },
            { u"stamp"_s, reminder.when.toSecsSinceEpoch() },
        });
    }
    m_workspace = m_store.workspaceApps().join(u", "_s);
    m_learned.clear();
    const QList<LearnedPhrases::Entry> learned = m_phrases.list();
    if (!m_phrases.error().isEmpty() && m_error.isEmpty())
        m_error = m_phrases.error();
    for (const LearnedPhrases::Entry &entry : learned) {
        QString action = LearnedPhrases::label(entry.kind, entry.value);
        // Une action que la liste ne propose pas (apprise en la redisant) : son nom technique
        if (action.isEmpty())
            action = entry.value.isEmpty() ? entry.kind : entry.kind + u" · "_s + entry.value;
        m_learned.append(QVariantMap { { u"phrase"_s, entry.phrase }, { u"action"_s, action } });
    }
    emit changed();
}

void AiriSettings::refresh()
{
    reload({});
}

bool AiriSettings::addFact(const QString &fact)
{
    const bool ok = m_store.addFact(fact);
    reload(ok ? QString() : m_store.error());
    return ok;
}

void AiriSettings::removeFact(const QString &fact)
{
    // Par son texte : la liste a pu changer depuis son affichage
    QStringList facts;
    const int index = m_store.facts(&facts) ? facts.indexOf(fact) : -1;
    reload(index < 0 || m_store.removeFactAt(index) ? QString() : m_store.error());
}

void AiriSettings::cancelReminder(const QString &text, qint64 stamp)
{
    const bool ok = m_reminders.remove({ QDateTime::fromSecsSinceEpoch(stamp), text });
    reload(ok ? QString() : m_reminders.error());
}

void AiriSettings::forgetLearned(const QString &phrase)
{
    // Par sa phrase : la liste a pu changer depuis son affichage
    const bool ok = m_phrases.remove(phrase);
    reload(ok ? QString() : m_phrases.error());
}

void AiriSettings::setWorkspaceApps(const QString &apps)
{
    const bool ok = m_store.setWorkspaceApps(apps.split(u',', Qt::SkipEmptyParts));
    reload(ok ? QString() : m_store.error());
}

void AiriSettings::openHistory()
{
    const QString airi = QStandardPaths::findExecutable(u"nashi-airi"_s);
    if (airi.isEmpty() || !QProcess::startDetached(airi, {}))
        reload(tr("Airi est introuvable."));
}
