#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

// Ce que Nashi Web sait des adresses et des noms de sites, sans moteur Web :
// testé dans tests/tst_web.cpp. Nashi Core s'en sert aussi (« ouvre YouTube »).
namespace WebLogic {

// Les moteurs de recherche proposés ; « url » a un « %1 » pour la recherche
// encodée. Le premier est le défaut.
struct SearchEngine
{
    QString id;
    QString name;
    QString url;
};
QList<SearchEngine> searchEngines();

// Les réglages de Nashi Web (Réglages › Web), gardés dans
// ~/.config/Nashi/NashiWeb.conf : lus par Nashi Web, par la ligne et par Nashi
// Core. Un identifiant inconnu rend le défaut.
QString searchEngine();
void setSearchEngine(const QString &id);
// Garder cookies et connexions d'une fois sur l'autre (oui par défaut)
bool keepLogins();
void setKeepLogins(bool keep);

// Les sites que tout le monde nomme : « youtube » → https://www.youtube.com
QUrl knownSite(const QString &name);
QStringList knownSiteNames();

// « https://exemple.org/x », « www.exemple.org », « exemple.org/chemin » : une
// adresse. Rien d'autre n'en est une (« notes.txt », « bonjour »)
QUrl addressFrom(const QString &text);

// Le site nommé, ou l'adresse tapée ; invalide sinon
QUrl resolve(const QString &text);

// Les résultats d'une recherche, avec le moteur choisi
QUrl searchUrl(const QString &query);
QUrl searchUrl(const QString &query, const QString &engine);

// Seuls http et https s'ouvrent : jamais file://, javascript: ou autre
bool isOpenable(const QUrl &url);

// Nom lisible d'une adresse : « www.youtube.com » → « youtube.com »
QString hostName(const QUrl &url);

// Une page correspond à ce qu'on a dit (« youtube »), par titre ou adresse
bool pageMatches(const QString &title, const QUrl &url, const QString &wanted);

}
