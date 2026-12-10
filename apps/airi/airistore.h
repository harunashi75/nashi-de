#pragma once

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Données d'Airi : les mêmes fichiers JSON qu'Airi Mini (mémoire,
// profil, conversations). Un fichier illisible n'est jamais écrasé ;
// chaque remplacement garde la version précédente en .bak.
class AiriStore
{
    Q_DECLARE_TR_FUNCTIONS(AiriStore)

public:
    static constexpr int MaxFacts = 200;
    static constexpr int MaxFactLength = 1000;

    explicit AiriStore(const QString &directory);

    // Dernière erreur d'une opération qui a échoué
    QString error() const { return m_error; }
    QString directory() const { return m_directory; }

    bool facts(QStringList *facts);
    bool addFact(const QString &fact);
    bool removeFactAt(int index);

    // Fichier de profil (« identity », « relationship »…) ; absent : objet vide
    bool readProfile(const QString &name, QJsonObject *object);
    // Applications de « prépare mon espace de travail »
    QStringList workspaceApps();
    bool setWorkspaceApps(const QStringList &apps);

    bool writeProfile(const QString &name, const QJsonObject &object);

    // Conversations, la plus récente d'abord : id, title, updated_at
    QJsonArray sessions(const QString &query = {});
    bool readSession(const QString &id, QJsonObject *session);
    // Met aussi à jour updated_at
    bool saveSession(QJsonObject session);
    bool deleteSession(const QString &id);
    static QJsonObject newSession();

    // Export et import au format « airi-mini-export », version 1
    bool exportBundle(QJsonObject *bundle);
    // Ancienne installation (dossier d'Airi Mini ou son dossier data/)
    bool bundleFromFolder(const QString &folder, QJsonObject *bundle);
    // Ce qu'un import ferait : sessions_new, sessions_existing,
    // facts_new, profile_files. N'écrit rien.
    bool previewImport(const QJsonObject &bundle, QJsonObject *preview);
    // Ajoute les conversations et souvenirs absents ; le profil n'est
    // remplacé que sur demande
    bool importBundle(const QJsonObject &bundle, bool includeProfile, QJsonObject *report);

private:
    struct Bundle;

    bool fail(const QString &message);
    bool readFile(const QString &path, QJsonObject *object);
    bool writeFile(const QString &path, const QJsonObject &object);
    bool writeFacts(const QStringList &facts);
    QString sessionPath(const QString &id) const;
    QString profilePath(const QString &name) const;
    bool parseBundle(const QJsonObject &json, Bundle *bundle);

    QString m_directory;
    QString m_error;
};
