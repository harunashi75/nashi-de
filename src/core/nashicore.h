#pragma once

#include "capability.h"

#include <QList>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class IntentEngine;

namespace Core {

class Journal;

// Nashi Core : le moteur central. Il reçoit les demandes de la barre
// « Demande » et d'Airi, les rattache à une capacité enregistrée, vérifie ce
// qu'elle exige (confirmation des actions sensibles), l'exécute, garde le
// contexte des demandes successives et annonce chaque résultat (au bureau,
// à Airi, à Nashi Spatial) par le signal « responded ».
//
// Il n'agit que par les capacités enregistrées : aucune phrase n'est jamais
// exécutée comme une commande.
class NashiCore : public QObject, public Actions
{
    Q_OBJECT
    // « idle » ; « awaiting » : une confirmation ou un choix est attendu
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    // Change quand une donnée des réponses change (voir watch)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    // Une capacité travaille encore : son résultat arrivera (Capability::runLater)
    Q_PROPERTY(bool working READ working NOTIFY workingChanged)

public:
    explicit NashiCore(const IntentEngine *engine, QObject *parent = nullptr);

    void add(const Capability &capability);

    // Le journal de confiance (journal.h) : chaque action qui change quelque
    // chose y est écrite, avec qui l'a faite et pourquoi
    void setJournal(Journal *journal) { m_journal = journal; }
    Journal *journal() const { return m_journal; }
    // Qui agit, et pourquoi : Airi (« tu l'avais demandé ») par défaut ;
    // Permissions le change le temps de la demande d'un autre programme.
    // Des identifiants (Journal::Who, Journal::Why) ou le nom d'un
    // programme : le journal les traduit en les montrant.
    struct Origin {
        QString who;
        QString why;
    };
    Origin origin() const { return m_origin; }
    void setOrigin(const Origin &origin) { m_origin = origin; }
    void resetOrigin();
    // Une demande refusée (Permissions) : écrite au journal, rien n'est
    // fait. « program » : son nom, vide s'il est inconnu ; « why » : un
    // Journal::Why ; « text » : la ligne telle qu'écrite maintenant
    void refuse(const Intent &intent, const QString &program, const QString &why, const QString &text);
    const QList<Capability> &capabilities() const { return m_capabilities; }
    const Capability *find(const QString &kind) const;
    QString state() const { return m_pending.active() ? QStringLiteral("awaiting") : QStringLiteral("idle"); }

    int revision() const { return m_revision; }
    bool working() const { return m_working > 0; }

    using Reply = Capability::Reply;

    // « encore » et « mets plutôt 40 » deviennent la demande précédente. Faux
    // si rien ne s'y rapporte ; les autres demandes restent telles quelles
    bool resolve(Intent *intent) override;
    // La question à poser avant d'exécuter cette demande, vide si elle n'en
    // demande pas
    QString confirmationFor(const Intent &intent) const;
    // Défait la dernière action qui peut l'être. « done » : seulement si le
    // résultat est « later », quand c'est vraiment fait
    ActionResult undo(const Reply &done = {});
    // Ce qui serait défait (sa réponse d'origine), vide s'il n'y a rien
    QString lastUndoable() const { return m_undo.isEmpty() ? QString() : m_undo.last().label; }

    // Les réponses affichées pour une demande comprise : voir Capability::answer.
    // « confirm » est vrai pour une ligne dont la demande exige un oui
    Q_INVOKABLE QVariantList answers(const QString &kind, const QString &value = {}) const;
    // Pour un texte qui n'est pas une demande : les lignes proposées en haut de
    // la liste, ou (last) tout en bas
    Q_INVOKABLE QVariantList suggestions(const QString &text, bool last = false) const;
    // À appeler quand la demande apparaît : la capacité va chercher ce qu'il lui faut
    Q_INVOKABLE void prepare(const QString &kind, const QString &value = {}) const;
    // Les réponses changent avec ce signal de la source
    template<typename Source, typename Signal>
    void watch(const Source *source, Signal signal)
    {
        connect(source, signal, this, &NashiCore::touch);
    }

    // Une demande déjà comprise (Actions : Airi, barre « Demande »)
    ActionResult run(const Intent &intent) override { return execute(intent, false); }
    ActionResult runConfirmed(const Intent &intent) override { return execute(intent, true); }
    // Si la capacité répond plus tard, le résultat est « later » et la suite
    // vient par « responded »
    ActionResult execute(const Intent &intent, bool confirmed) { return start(intent, confirmed, {}); }
    // Le vrai résultat, tout de suite ou plus tard : « done » est toujours
    // appelée, une seule fois
    void executeLater(const Intent &intent, bool confirmed, const Reply &done);

    // Une phrase, comprise par IntentEngine. { understood, reply, awaiting,
    // opened, failed } ; « understood » faux : ni Core ni ses capacités ne
    // la traitent en entier (Airi y répondra)
    QVariantMap ask(const QString &text);
    // Réponse à la question en attente
    QVariantMap answer(bool yes);

    // Pour le QML et D-Bus : une demande comprise → { message, failed,
    // opened, confirm, choices, choiceKind, later }
    Q_INVOKABLE QVariantMap request(const QString &kind, const QString &value = {}, bool confirmed = false);
    Q_INVOKABLE QVariantList describeCapabilities() const;
    // Les pages de Réglages, { id, glyph, title }, pour la ligne
    Q_INVOKABLE QVariantList settingsPages() const;
    const IntentEngine *engine() const { return m_engine; }

    // Interface éphémère : un contrôle par son nom (« son », « lumière »)
    // → { name, title, parts } (controls.h) ; parts vide : personne ne le
    // déclare. Ses parties viennent de toutes les capacités qui le déclarent
    Q_INVOKABLE QVariantMap control(const QString &name) const;
    // Le contrôle qu'une demande réussie fait apparaître, vide sinon
    Q_INVOKABLE QString controlFor(const QString &kind) const;
    // Tous les contrôles déclarés : [{ name, title }]
    Q_INVOKABLE QVariantList controlList() const;
    // Le montrer (barre, Airi, D-Bus) : ce qu'il faut est cherché, puis le
    // bureau le dessine (controlRequested)
    Q_INVOKABLE bool showControl(const QString &name);
    // Ce que le contrôle demande avant d'être lu (appareils, réseaux, apps) ;
    // showControl s'en charge, le bureau seul l'appelle quand un réglage
    // réussi montre son contrôle
    Q_INVOKABLE void prepareControl(const QString &name) const;
    // Un geste continu (glisser un niveau) : chaque valeur s'applique tout
    // de suite, sans qu'Airi le dise ; « annule » revient à la valeur
    // d'avant le geste, que settle() termine
    Q_INVOKABLE QVariantMap adjust(const QString &kind, const QString &value);
    Q_INVOKABLE void settle() { m_gesture.clear(); }
    // Un geste direct dans un contrôle (un interrupteur, un choix) : il se
    // fait et se défait, mais n'est pas écrit au journal — c'est toi qui
    // l'as fait, pas Nashi pour toi. Une action sensible renvoie d'abord sa
    // question (« confirm ») ; « confirmed » : le second geste qui y répond
    Q_INVOKABLE QVariantMap set(const QString &kind, const QString &value = {}, bool confirmed = false);
    // Défait une ligne précise du journal ; { message, failed }
    Q_INVOKABLE QVariantMap undoEntry(qint64 id);

    static QVariantMap toMap(const ActionResult &result);

signals:
    // Une demande vient d'être traitée : ok est faux si elle a échoué
    void responded(const QString &kind, bool ok, const QString &message);
    // Une capacité répondra plus tard : de quoi patienter
    void waiting(const QString &kind, const QString &message);
    void stateChanged();
    void revisionChanged();
    void workingChanged();
    // Le bureau doit dessiner ce contrôle (EphemeralWindow)
    void controlRequested(const QString &name);

private slots:
    void touch();

private:
    struct Pending {
        QList<Intent> confirm;
        QList<std::pair<QString, QString>> choices;
        QString choiceKind;
        bool active() const { return !confirm.isEmpty() || !choices.isEmpty(); }
    };

    QVariantList withConfirmation(QVariantList rows) const;
    QString question(const Capability &capability, const Intent &intent) const;
    void setPending(const Pending &pending);
    QVariantMap runIntents(const QList<Intent> &intents, bool confirmed = false);

    // Comment une demande a été faite : gardé jusqu'à son résultat, qui peut
    // arriver après d'autres demandes
    struct Context {
        Origin origin;
        bool undoing = false;
        bool direct = false;
        int depth = 0;
        // Le résultat n'est pas arrivé tout de suite
        bool late = false;
    };
    // « done » n'est appelée que si le résultat rendu est « later »
    ActionResult start(const Intent &intent, bool confirmed, const Reply &done);
    // Le résultat est là : « annule », le journal, l'annonce
    void conclude(const Intent &intent, const ActionResult &result, const Context &context);

    const IntentEngine *m_engine;
    QList<Capability> m_capabilities;
    Pending m_pending;
    // Dernière demande, pour « encore » et « mets plutôt 40 »
    Intent m_last;
    int m_revision = 0;
    // Combien de demandes attendent encore leur résultat
    int m_working = 0;
    struct Undo {
        QString label;
        Intent intent;
        qint64 entry = 0;   // sa ligne du journal
    };
    QList<Undo> m_undo;
    bool m_undoing = false;
    // Le geste en cours (adjust) : sa demande, déjà inscrite pour « annule »
    QString m_gesture;
    Journal *m_journal = nullptr;
    Origin m_origin;
    bool m_direct = false;
    int m_depth = 0;
    static bool reading(const QString &kind);
    QString controlName(const QString &name) const;
};

}
