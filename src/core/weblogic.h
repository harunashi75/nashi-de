#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

// Adresses, noms de sites et moteurs de recherche, sans moteur Web : testé
// dans tests/tst_web.cpp. Nashi Core s'en sert (« ouvre YouTube »).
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

// Le moteur de recherche de la ligne (Réglages › Web), gardé dans
// ~/.config/Nashi/NashiWeb.conf. Un identifiant inconnu rend le défaut.
QString searchEngine();
void setSearchEngine(const QString &id);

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

}
