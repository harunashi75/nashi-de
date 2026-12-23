#include "webcapabilities.h"

#include "weblogic.h"

#include <QProcess>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

ActionResult failure(const QString &text)
{
    ActionResult result { text };
    result.failed = true;
    return result;
}

// « youtube.com » plutôt que « https://www.youtube.com/ »
QString label(const QString &text, const QUrl &url)
{
    return WebLogic::knownSite(text).isValid() ? text.trimmed() : WebLogic::hostName(url);
}

}

WebCapabilities::WebCapabilities(const Opener &opener)
    : m_opener(opener)
{
    if (!m_opener) {
        m_opener = [](const QUrl &url) {
            QProcess::startDetached(u"xdg-open"_s, { url.toString(QUrl::FullyEncoded) });
        };
    }
}

void WebCapabilities::registerIn(NashiCore &core)
{
    Capability web;
    web.id = u"web"_s;
    web.title = tr("Web");
    web.kinds = { u"web.open"_s, u"web.search"_s };
    web.run = [this](const Intent &intent) {
        return intent.kind == "web.open"_L1 ? open(intent) : search(intent);
    };
    // Un texte qui nomme un site ou une adresse propose de l'ouvrir ; n'importe
    // quel autre propose de le chercher, en dernier
    web.suggest = [this](const QString &text) { return siteRows(text); };
    web.offer = [this](const QString &text) {
        return text.simplified().size() >= 3 ? QVariantList { searchRow(text) } : QVariantList();
    };
    core.add(web);

    // « ouvre YouTube » : ce n'est pas une application, c'est un site. Les
    // applications gardent la priorité ; le Web prend ce qu'elles ne trouvent pas
    if (const Capability *apps = core.find(u"app.open"_s)) {
        Capability wrapped = *apps;
        const auto inner = apps->run;
        wrapped.run = [this, inner](const Intent &intent) {
            const ActionResult result = inner(intent);
            if (result.failed && intent.kind == "app.open"_L1 && WebLogic::resolve(intent.value).isValid())
                return open({ u"web.open"_s, intent.value });
            return result;
        };
        core.add(wrapped);
    }
}

ActionResult WebCapabilities::open(const Intent &intent)
{
    const QUrl url = WebLogic::resolve(intent.value);
    if (!url.isValid())
        return failure(tr("Je ne connais pas ce site : « %1 ». Dis « recherche %1 » pour le chercher.").arg(intent.value));
    m_opener(url);
    ActionResult result { tr("J’ouvre %1.").arg(label(intent.value, url)) };
    result.opened = true;
    return result;
}

ActionResult WebCapabilities::search(const Intent &intent)
{
    const QString query = intent.value.simplified();
    if (query.isEmpty())
        return failure(tr("Que veux-tu que je cherche ?"));
    m_opener(WebLogic::searchUrl(query));
    ActionResult result { tr("Je cherche « %1 » sur le web.").arg(query) };
    result.opened = true;
    return result;
}

QVariantList WebCapabilities::siteRows(const QString &text) const
{
    const QUrl url = WebLogic::resolve(text);
    if (!url.isValid())
        return {};
    return { QVariantMap { { u"glyph"_s, u"action-search"_s },
                           { u"title"_s, tr("Ouvrir %1").arg(label(text, url)) },
                           { u"subtitle"_s, tr("Web · %1").arg(WebLogic::hostName(url)) },
                           { u"kind"_s, u"web.open"_s }, { u"value"_s, text.trimmed() }, { u"ui"_s, QString() } } };
}

QVariantMap WebCapabilities::searchRow(const QString &text) const
{
    return { { u"glyph"_s, u"action-search"_s },
             { u"title"_s, tr("Rechercher « %1 » sur le web").arg(text.simplified()) },
             { u"subtitle"_s, tr("Web") },
             { u"kind"_s, u"web.search"_s }, { u"value"_s, text.simplified() }, { u"ui"_s, QString() } };
}

}
