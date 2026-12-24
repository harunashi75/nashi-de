#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QList>
#include <QLocale>
#include <QObject>
#include <QRegularExpression>
#include <QStringList>
#include <QVariant>

// Une demande comprise : « volume.set » 30, « app.open » terminal…
struct Intent {
    QString kind;
    QString value;
    // Reconnue seulement après correction d'une faute de frappe
    bool corrected = false;
};

// Moteur d'intentions d'Airi et de la barre « Demande », sans modèle de
// langage : normalisation, expressions régulières et synonymes lus
// dans les dictionnaires (fr.json, en.json), tolérance aux fautes.
class IntentEngine : public QObject
{
    Q_OBJECT

public:
    explicit IntentEngine(QObject *parent = nullptr);

    // Le lexique d'une langue : des clés d'actions et leurs façons de les
    // dire (lexicon/<langue>.json). Chargés au démarrage : le français,
    // l'anglais et la langue du système. Public pour les tests.
    void loadLexicon(const QString &path);
    // Le lexique d'une langue (« ja_JP », sinon « ja »), s'il existe et
    // n'est pas déjà chargé : la langue de Nashi vient de changer. Les
    // autres restent, comprendre plus ne gêne pas.
    void loadLanguage(const QLocale &locale);
    // Un lexique existe pour cette langue (« ja_JP », sinon « ja »)
    static bool hasLexicon(const QLocale &locale);

    // Les mots d'un lexique pour la ligne, des langues chargées : ceux qui
    // trouvent une action (« lock » : « verrouiller écran lock screen »)…
    Q_INVOKABLE QString words(const QString &id) const { return m_words.value(id).join(u' '); }
    // … et la liste que demande un texte entier (« apps », « tray »,
    // « clipboard »), ou vide
    Q_INVOKABLE QString listFor(const QString &text) const;

    // Ce qu'Airi a appris de l'utilisateur (learned.json) : relu à chaque
    // changement du fichier. Sans appel, rien n'est appris.
    void setLearnedFile(const QString &path);
    // Relire le fichier tout de suite (Airi vient d'y écrire)
    void reloadLearned();

    // Pour la barre « Demande », pendant la frappe : une seule demande
    // parmi celles qu'elle sait afficher, sans correction. { kind,
    // value } ou null
    Q_INVOKABLE QVariant parse(const QString &text) const;

    // La phrase est une demande ou une commande qu'Airi comprend
    Q_INVOKABLE bool understands(const QString &text) const
    {
        return isCommand(text) || !analyze(text).isEmpty();
    }
    // Les demandes de la phrase, { kind, value }, pour les annoncer
    Q_INVOKABLE QVariantList requests(const QString &text) const;
    // « /retiens … », « retiens ceci : … » : voir Assistant
    static bool isCommand(const QString &text);

    // Pour Airi : toutes les demandes de la phrase, dans l'ordre. Vide
    // si elle n'est pas comprise en entier
    QList<Intent> analyze(const QString &text) const;

    // Minuscules sans accents, de même longueur que le texte d'entrée
    static QString fold(const QString &text);
    // Distance d'une lettre (ajoutée, oubliée, changée ou inversée)
    static bool oneTypoApart(const QString &a, const QString &b);

private:
    struct Rule {
        QString kind;
        QRegularExpression pattern;
        QString value;
        QString map;
        bool raw = false;
        // Motif attrape-tout : essayé après tous les autres
        bool fallback = false;
        // Cherché dans la phrase entière, avant tout autre traitement
        bool urgent = false;
        int minimum = -1;
        int maximum = -1;
    };

    void load(const QString &path);
    bool match(const QString &text, Intent *intent) const;
    QList<Intent> understand(const QString &text) const;
    QString strip(const QString &text) const;
    QString correct(const QString &text) const;

    QList<Rule> m_rules;
    QList<QRegularExpression> m_fillers;
    QStringList m_connectors;
    QStringList m_vocabulary;
    QHash<QString, QHash<QString, QString>> m_maps;
    // Action de la ligne → mots qui la trouvent ; texte entier → liste
    QHash<QString, QStringList> m_words;
    QHash<QString, QString> m_lists;
    // Phrase apprise (sans accents ni majuscules) → demande
    QHash<QString, Intent> m_learned;
    // Phrase entière d'un lexique, sans trou → clé (« volume.up »,
    // « capture:region » : une action et sa valeur fixe)
    QHash<QString, QString> m_exact;
    // Actions dont la valeur garde ses majuscules (« raw ») ou qui se
    // cherchent dans toute la phrase (« urgent ») : les règles des
    // dictionnaires le disent, les phrases des lexiques en héritent
    QSet<QString> m_rawKinds;
    QSet<QString> m_urgentKinds;
    QSet<QString> m_kinds;
    // Lexiques déjà chargés (chemins)
    QSet<QString> m_lexicons;
    QString m_learnedFile;
    QFileSystemWatcher m_learnedWatcher;
};
