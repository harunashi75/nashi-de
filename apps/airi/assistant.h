#pragma once

#include "actions.h"
#include "airistore.h"
#include "voice.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// Ce que l'interface demande à Airi : conversations, commandes,
// mémoire, import et export. Sans modèle de langage : les réponses
// viennent de phrases écrites d'avance.
class Assistant : public QObject
{
    Q_OBJECT
    // Change à chaque écriture : les listes QML se relisent
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)

public:
    static constexpr int MaxMessageLength = 8000;
    static constexpr int MaxSavedMessages = 1000;

    // Sans « actions », Airi comprend mais n'agit pas
    explicit Assistant(const QString &directory, Actions *actions = nullptr, QObject *parent = nullptr);

    int revision() const { return m_revision; }
    QString error() const { return m_error; }
    QString name();

    Q_INVOKABLE QVariantList sessions(const QString &query = {});
    Q_INVOKABLE QVariantList messages(const QString &id);
    // Identifiant vide : nouvelle conversation. Rend l'identifiant, ou
    // une chaîne vide si rien n'a été enregistré (voir error)
    Q_INVOKABLE QString send(const QString &id, const QString &text);
    // Demande venue d'ailleurs (barre « Demande »), dans une même
    // conversation : { reply, awaiting, opened }
    QVariantMap ask(const QString &text);
    Q_INVOKABLE bool rename(const QString &id, const QString &title);
    Q_INVOKABLE bool remove(const QString &id);

    Q_INVOKABLE QStringList facts();
    Q_INVOKABLE bool addFact(const QString &fact);
    Q_INVOKABLE bool removeFact(int index);

    Q_INVOKABLE bool exportTo(const QString &path);
    // Fichier d'export ou ancien dossier. { error } en cas d'échec
    Q_INVOKABLE QVariantMap previewImport(const QString &path);
    Q_INVOKABLE QVariantMap importFrom(const QString &path, bool includeProfile);

    // La langue de Nashi a changé (QLocale::setDefault) : Airi comprend et
    // répond dans la nouvelle
    void followLanguage();

signals:
    void changed();

private:
    bool finish(bool ok);
    bool load(const QString &path, QJsonObject *bundle);
    QString userName();
    QString reply(const QString &session, const QString &text);
    // *failed : l'action n'a pas abouti
    // confirmed : l'utilisateur a déjà dit oui à la question
    QString perform(const QString &session, const Intent &intent, bool *failed = nullptr, bool confirmed = false);
    Voice::Character character();
    // Noter, lister ou annuler un rappel
    QString remind(const Intent &intent);
    // Retenir qu'une phrase veut dire cette demande ; faux si elle n'est pas retenable
    bool learn(const QString &phrase, const Intent &intent);
    // Une demande qui agit : pas la conversation, pas « encore », pas un rappel
    static bool learnable(const Intent &intent);
    // La réponse d'Airi à une phrase pas comprise, quand elle propose de l'apprendre
    QString offerToLearn(const QString &session, const QString &text, const Voice::Character &self);
    // L'utilisateur répond à cette offre : { réponse, vrai } ; faux si ce n'en est pas une réponse
    std::pair<QString, bool> learnFrom(const QString &session, const QString &phrase, const QString &text,
        const QString &folded, const Voice::Character &self);
    // Faux et message dans *error si la commande est refusée
    bool command(QJsonObject &session, const QString &text, QString *answer, QString *error);

    // Question posée dans une conversation : confirmer, ou choisir
    struct Pending {
        QString session;
        QList<Intent> confirm;
        QList<std::pair<QString, QString>> choices;
        QString choiceKind;
        // Une phrase pas comprise : Airi attend ce que l'utilisateur voulait dire
        QString teach;
    };

    QString m_directory;
    AiriStore m_store;
    IntentEngine m_engine;
    Voice m_voice;
    // « /humeur » de la conversation en cours
    QString m_sessionMood;
    Actions *m_actions = nullptr;
    Pending m_pending;
    // Conversation des demandes venues d'ailleurs
    QString m_askSession;
    bool m_opened = false;
    // Dernière demande, pour « encore » et « mets plutôt 40 »
    std::pair<QString, Intent> m_last;
    QString m_error;
    int m_revision = 0;
};
