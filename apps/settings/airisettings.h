#pragma once

#include "airistore.h"
#include "learnedphrases.h"
#include "reminders.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>

// Ce qu'Airi sait de toi, depuis Réglages : souvenirs, rappels et
// espace de travail, dans les mêmes fichiers qu'elle
class AiriSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList facts READ facts NOTIFY changed)
    // Du plus proche au plus lointain : { text, time, stamp }
    Q_PROPERTY(QVariantList reminders READ reminders NOTIFY changed)
    // Ce qu'Airi a appris de toi : { phrase, action }
    Q_PROPERTY(QVariantList learned READ learned NOTIFY changed)
    Q_PROPERTY(QString workspaceApps READ workspaceApps NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    // La langue de Nashi, si Airi n'en a pas de lexique (« japonais ») ;
    // vide si elle la comprend
    Q_PROPERTY(QString missingLexicon READ missingLexicon NOTIFY changed)

public:
    explicit AiriSettings(const QString &directory, QObject *parent = nullptr);

    QStringList facts() const { return m_facts; }
    QVariantList reminders() const { return m_upcoming; }
    QVariantList learned() const { return m_learned; }
    QString workspaceApps() const { return m_workspace; }
    QString error() const { return m_error; }
    QString missingLexicon() const;

    // Airi a pu écrire entre-temps
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool addFact(const QString &fact);
    Q_INVOKABLE void removeFact(const QString &fact);
    Q_INVOKABLE void cancelReminder(const QString &text, qint64 stamp);
    Q_INVOKABLE void forgetLearned(const QString &phrase);
    // Noms séparés par des virgules ; vide : Editor et Terminal
    Q_INVOKABLE void setWorkspaceApps(const QString &apps);
    Q_INVOKABLE void openHistory();

signals:
    void changed();

private:
    void reload(const QString &error);

    AiriStore m_store;
    Reminders m_reminders;
    QStringList m_facts;
    QVariantList m_upcoming;
    QVariantList m_learned;
    LearnedPhrases m_phrases;
    QString m_workspace;
    QString m_error;
};
