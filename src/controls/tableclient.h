#pragma once

#include <QString>
#include <QStringList>

// Le tableau (ou la page) ouvert dans le Lecteur, pour les demandes de la ligne (« trie
// par rareté », « combien de rares »). Chaque Lecteur publie org.nashi.Table ;
// on s'adresse à celui qu'on a touché en dernier.
class TableClient
{
public:
    struct State {
        QString service;
        QString name;           // vide : aucun tableau ouvert
        QStringList columns;
        QStringList rows;       // cases séparées par des tabulations
        QString kind = QStringLiteral("table"); // ou « page » : alors ni colonnes ni lignes
    };

    virtual ~TableClient() = default;
    virtual State current() const;
    virtual void ask(const QString &service, const QString &verb, const QString &value);

    // La colonne que désigne « rareté » ou « rarete », -1 sinon
    static int column(const QStringList &columns, const QString &word);
    // Les lignes dont une case contient ce mot (« rares » : « rare »)
    static int count(const QStringList &rows, const QString &word);
};
