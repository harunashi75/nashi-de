#pragma once

#include <QJsonArray>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// Notes de Nashi Notes, dans un fichier JSON local.
// Chaque note : id, title, text, updated (ms depuis 1970).
class NoteStore : public QObject
{
    Q_OBJECT
    // Change à chaque écriture ou rechargement : les vues s'y abonnent
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)

public:
    explicit NoteStore(const QString &path, QObject *parent = nullptr);

    int revision() const { return m_revision; }
    QString error() const { return m_error; }

    // Les plus récentes d'abord ; la recherche ignore la casse
    Q_INVOKABLE QVariantList notes(const QString &query = {}) const;
    // Vide si la note n'existe pas
    Q_INVOKABLE QVariantMap note(const QString &id) const;
    // Crée la note (id vide) ou la remplace. Renvoie son id, vide si échec.
    Q_INVOKABLE QString save(const QString &id, const QString &title, const QString &text);
    Q_INVOKABLE bool remove(const QString &id);
    Q_INVOKABLE void reload();

    // Chemin proposé pour l'export : un fichier qui n'existe pas encore
    Q_INVOKABLE QString exportPath(const QString &title) const;
    // N'écrase jamais un fichier. Renvoie un message d'erreur, vide si réussi.
    Q_INVOKABLE QString exportText(const QString &path, const QString &title, const QString &text) const;

signals:
    void changed();

private:
    bool load();
    // Verrouille, relit, applique le changement puis écrit
    bool update(const QString &id, const QJsonObject &replacement);
    void notify();

    QString m_path;
    QString m_error;
    QJsonArray m_notes;
    int m_revision = 0;
};
