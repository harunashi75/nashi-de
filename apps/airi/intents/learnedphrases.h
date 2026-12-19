#pragma once

#include <QList>
#include <QString>

// Ce qu'Airi a appris de l'utilisateur : une phrase qu'elle ne comprenait
// pas, rattachée à une action qu'elle connaît. Un fichier JSON personnel
// (learned.json, dans le dossier d'Airi), lu par le moteur d'intentions du
// bureau et d'Airi, et par Réglages › Airi. Aucune langue n'y est écrite :
// la phrase est celle de l'utilisateur, dans la langue qu'il parle.
class LearnedPhrases
{
public:
    struct Entry {
        QString phrase;
        QString kind;
        QString value;
    };

    // Une action qu'on peut montrer dans une liste de choix
    struct Choice {
        QString kind;
        QString value;
        QString label;
    };

    static constexpr int MaxEntries = 500;
    static constexpr int MaxPhraseLength = 120;

    explicit LearnedPhrases(const QString &path) : m_path(path) {}

    // Fichier absent : liste vide. Illisible : liste vide et error()
    QList<Entry> list();
    // Remplace la phrase si elle existe déjà (sans tenir compte des accents
    // ni de la casse)
    bool add(const Entry &entry);
    bool remove(const QString &phrase);
    QString error() const { return m_error; }

    // Les actions qu'Airi propose quand elle ne comprend pas, dans la langue
    // de l'interface. Ni éteindre ni redémarrer : ça se dit, ça ne se devine pas.
    static QList<Choice> choices();
    // Le nom d'une action pour l'utilisateur ; vide si elle n'est pas dans choices()
    static QString label(const QString &kind, const QString &value);
    // Une phrase qu'on peut retenir
    static bool acceptable(const QString &phrase);

private:
    bool write(const QList<Entry> &entries);

    QString m_path;
    QString m_error;
};
