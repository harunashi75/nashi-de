#pragma once

#include <QString>
#include <QStringList>
#include <QUrl>

// Ce que Nashi Web sait des adresses et des noms de sites, sans moteur Web :
// testé dans tests/tst_web.cpp. Nashi Core s'en sert aussi (« ouvre YouTube »).
namespace WebLogic {

// Moteur de recherche par défaut ; « %1 » est la recherche encodée
inline constexpr auto SearchTemplate = "https://duckduckgo.com/?q=%1";

// Les sites que tout le monde nomme : « youtube » → https://www.youtube.com
QUrl knownSite(const QString &name);
QStringList knownSiteNames();

// « https://exemple.org/x », « www.exemple.org », « exemple.org/chemin » : une
// adresse. Rien d'autre n'en est une (« notes.txt », « bonjour »)
QUrl addressFrom(const QString &text);

// Le site nommé, ou l'adresse tapée ; invalide sinon
QUrl resolve(const QString &text);

// Les résultats d'une recherche
QUrl searchUrl(const QString &query);

// Seuls http et https s'ouvrent : jamais file://, javascript: ou autre
bool isOpenable(const QUrl &url);

// Nom lisible d'une adresse : « www.youtube.com » → « youtube.com »
QString hostName(const QUrl &url);

// Une page correspond à ce qu'on a dit (« youtube »), par titre ou adresse
bool pageMatches(const QString &title, const QUrl &url, const QString &wanted);

}
