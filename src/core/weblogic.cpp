#include "weblogic.h"

#include <QHash>
#include <QRegularExpression>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace {

QString fold(const QString &text)
{
    QString result = text.normalized(QString::NormalizationForm_D).toLower();
    result.remove(QRegularExpression(u"[\\x{0300}-\\x{036f}]"_s));
    return result.simplified();
}

const QHash<QString, QString> &sites()
{
    static const QHash<QString, QString> known {
        { u"youtube"_s, u"https://www.youtube.com"_s },
        { u"wikipedia"_s, u"https://fr.wikipedia.org"_s },
        { u"omg ubuntu"_s, u"https://www.omgubuntu.co.uk"_s },
        { u"omgubuntu"_s, u"https://www.omgubuntu.co.uk"_s },
        { u"netflix"_s, u"https://www.netflix.com"_s },
        { u"github"_s, u"https://github.com"_s },
        { u"reddit"_s, u"https://www.reddit.com"_s },
        { u"twitch"_s, u"https://www.twitch.tv"_s },
        { u"spotify"_s, u"https://open.spotify.com"_s },
        { u"gmail"_s, u"https://mail.google.com"_s },
        { u"google"_s, u"https://www.google.com"_s },
        { u"duckduckgo"_s, u"https://duckduckgo.com"_s },
        { u"openstreetmap"_s, u"https://www.openstreetmap.org"_s },
        { u"arch linux"_s, u"https://archlinux.org"_s },
        { u"archwiki"_s, u"https://wiki.archlinux.org"_s },
        { u"stack overflow"_s, u"https://stackoverflow.com"_s },
        { u"stackoverflow"_s, u"https://stackoverflow.com"_s },
        { u"le monde"_s, u"https://www.lemonde.fr"_s },
        { u"mastodon"_s, u"https://mastodon.social"_s },
    };
    return known;
}

}

namespace WebLogic {

QUrl knownSite(const QString &name)
{
    // « la page de YouTube », « le site Wikipédia » : seul le nom compte
    QString wanted = fold(name);
    wanted.remove(QRegularExpression(u"^(?:(?:le|la|les|un|une|the)\\s+)?(?:site|page|web)?\\s*(?:de|du|d'|of)?\\s*"_s));
    const auto found = sites().constFind(wanted.trimmed());
    return found == sites().cend() ? QUrl() : QUrl(found.value());
}

QStringList knownSiteNames()
{
    QStringList names = sites().keys();
    names.sort();
    return names;
}

QUrl addressFrom(const QString &text)
{
    const QString clean = text.trimmed();
    if (clean.isEmpty() || clean.contains(u' '))
        return {};
    static const QRegularExpression scheme(u"^[a-z][a-z0-9+.-]*://"_s, QRegularExpression::CaseInsensitiveOption);
    if (scheme.match(clean).hasMatch()) {
        const QUrl url(clean, QUrl::StrictMode);
        return url.isValid() && !url.host().isEmpty() && isOpenable(url) ? url : QUrl();
    }
    // Un nom de domaine : des mots séparés par des points, dont le dernier
    // est une extension connue (pas « notes.txt »)
    static const QRegularExpression host(
        uR"(^(?:www\.)?(?:[a-z0-9](?:[a-z0-9-]*[a-z0-9])?\.)+(?:com|org|net|fr|io|dev|app|co|uk|eu|info|tv|me|ai|be|ch|ca|de|es|it|us|xyz|wiki|news|tech|online|site|blog)(?::\d+)?(?:[/?#]\S*)?$)"_s,
        QRegularExpression::CaseInsensitiveOption);
    if (!host.match(clean).hasMatch())
        return {};
    const QUrl url(u"https://"_s + clean, QUrl::StrictMode);
    return url.isValid() ? url : QUrl();
}

QUrl resolve(const QString &text)
{
    const QUrl address = addressFrom(text);
    return address.isValid() ? address : knownSite(text);
}

QList<SearchEngine> searchEngines()
{
    return {
        { u"duckduckgo"_s, u"DuckDuckGo"_s, u"https://duckduckgo.com/?q=%1"_s },
        { u"qwant"_s, u"Qwant"_s, u"https://www.qwant.com/?q=%1"_s },
        { u"ecosia"_s, u"Ecosia"_s, u"https://www.ecosia.org/search?q=%1"_s },
        { u"startpage"_s, u"Startpage"_s, u"https://www.startpage.com/do/search?q=%1"_s },
        { u"brave"_s, u"Brave Search"_s, u"https://search.brave.com/search?q=%1"_s },
        { u"google"_s, u"Google"_s, u"https://www.google.com/search?q=%1"_s },
    };
}

namespace {

QSettings webSettings()
{
    return QSettings(u"Nashi"_s, u"NashiWeb"_s);
}

}

QString searchEngine()
{
    const QString id = webSettings().value(u"search/engine"_s).toString();
    const auto engines = searchEngines();
    for (const SearchEngine &engine : engines) {
        if (engine.id == id)
            return id;
    }
    return engines.first().id;
}

void setSearchEngine(const QString &id)
{
    const auto engines = searchEngines();
    for (const SearchEngine &engine : engines) {
        if (engine.id == id) {
            webSettings().setValue(u"search/engine"_s, id);
            return;
        }
    }
}

bool keepLogins()
{
    return webSettings().value(u"privacy/keepLogins"_s, true).toBool();
}

void setKeepLogins(bool keep)
{
    webSettings().setValue(u"privacy/keepLogins"_s, keep);
}

QUrl searchUrl(const QString &query, const QString &engine)
{
    const auto engines = searchEngines();
    QString pattern = engines.first().url;
    for (const SearchEngine &candidate : engines) {
        if (candidate.id == engine)
            pattern = candidate.url;
    }
    return QUrl(pattern.arg(QString::fromLatin1(QUrl::toPercentEncoding(query.simplified()))));
}

QUrl searchUrl(const QString &query)
{
    return searchUrl(query, searchEngine());
}

bool isOpenable(const QUrl &url)
{
    const QString scheme = url.scheme().toLower();
    return url.isValid() && (scheme == "http"_L1 || scheme == "https"_L1);
}

QString hostName(const QUrl &url)
{
    QString host = url.host();
    if (host.startsWith(u"www."_s))
        host.remove(0, 4);
    return host;
}

bool pageMatches(const QString &title, const QUrl &url, const QString &wanted)
{
    const QString key = fold(wanted);
    if (key.isEmpty())
        return false;
    // « omg ubuntu » retrouve omgubuntu.co.uk
    return fold(title).contains(key) || fold(hostName(url)).contains(key)
        || fold(hostName(url)).contains(QString(key).remove(u' '));
}

}
