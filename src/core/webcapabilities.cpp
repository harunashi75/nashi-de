#include "webcapabilities.h"

#include "weblogic.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

constexpr auto Service = "org.nashi.Web";
constexpr auto Path = "/org/nashi/Web";

QDBusMessage message(const QString &method)
{
    return QDBusMessage::createMethodCall(QLatin1String(Service), QLatin1String(Path),
        QLatin1String(Service), method);
}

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

WebCapabilities::WebCapabilities(const Gateway &gateway)
    : m_gateway(gateway)
{
    if (!m_gateway.post) {
        m_gateway.post = [](const QString &method, const QString &argument) {
            QDBusMessage call = message(method);
            call.setAutoStartService(true);
            call << argument;
            QDBusConnection::sessionBus().asyncCall(call, 5000);
        };
    }
    if (!m_gateway.call) {
        m_gateway.call = [](const QString &method, const QString &target) -> std::optional<bool> {
            QDBusMessage call = message(method);
            // Sans nashi-web, il n'y a pas de page : on ne le lance pas pour ça
            call.setAutoStartService(false);
            call << target;
            const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 3000);
            if (reply.type() != QDBusMessage::ReplyMessage)
                return std::nullopt;
            return reply.arguments().value(0).toBool();
        };
    }
    if (!m_gateway.pages) {
        m_gateway.pages = [] {
            QDBusMessage call = message(u"Pages"_s);
            call.setAutoStartService(false);
            const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 3000);
            QVariantList pages;
            if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
                return pages;
            const auto list = qdbus_cast<QVariantList>(reply.arguments().first().value<QDBusArgument>());
            for (const QVariant &entry : list)
                pages.append(qdbus_cast<QVariantMap>(entry.value<QDBusArgument>()));
            return pages;
        };
    }
}

void WebCapabilities::registerIn(NashiCore &core)
{
    Capability web;
    web.id = u"web"_s;
    web.title = tr("Web");
    web.kinds = { u"web.open"_s, u"web.search"_s, u"web.back"_s, u"web.forward"_s, u"web.reload"_s,
                  u"web.close"_s, u"web.list"_s };
    web.run = [this](const Intent &intent) {
        if (intent.kind == "web.open"_L1)
            return open(intent);
        if (intent.kind == "web.search"_L1)
            return search(intent);
        if (intent.kind == "web.list"_L1) {
            QStringList lines;
            for (const QVariant &row : answerList(intent))
                lines.append(row.toMap().value(u"title"_s).toString());
            return ActionResult { lines.join(u'\n') };
        }
        return navigate(intent);
    };
    web.answer = [this](const Intent &intent) { return answerList(intent); };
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
            if (result.failed && intent.kind == "app.close"_L1) {
                const auto closed = m_gateway.call(u"Close"_s, intent.value);
                if (closed.value_or(false)) {
                    ActionResult done { tr("Je ferme %1.").arg(intent.value) };
                    return done;
                }
            }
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
    m_gateway.post(u"Open"_s, url.toString());
    ActionResult result { tr("J’ouvre %1.").arg(label(intent.value, url)) };
    result.opened = true;
    result.undoKind = u"web.close"_s;
    result.undoValue = label(intent.value, url);
    return result;
}

ActionResult WebCapabilities::search(const Intent &intent)
{
    const QString query = intent.value.simplified();
    if (query.isEmpty())
        return failure(tr("Que veux-tu que je cherche ?"));
    m_gateway.post(u"Search"_s, query);
    ActionResult result { tr("Je cherche « %1 » sur le web.").arg(query) };
    result.opened = true;
    return result;
}

ActionResult WebCapabilities::navigate(const Intent &intent)
{
    static const QHash<QString, QString> methods {
        { u"web.back"_s, u"Back"_s }, { u"web.forward"_s, u"Forward"_s },
        { u"web.reload"_s, u"Reload"_s }, { u"web.close"_s, u"Close"_s },
    };
    const auto answer = m_gateway.call(methods.value(intent.kind), intent.value);
    if (!answer.has_value())
        return failure(tr("Aucune page web n’est ouverte."));
    if (!*answer) {
        return failure(intent.value.isEmpty() ? tr("Aucune page web n’est ouverte.")
                                              : tr("Je ne vois pas de page « %1 ».").arg(intent.value));
    }
    const QString name = intent.value.isEmpty() ? tr("la page") : intent.value;
    if (intent.kind == "web.back"_L1)
        return { tr("Page précédente.") };
    if (intent.kind == "web.forward"_L1)
        return { tr("Page suivante.") };
    if (intent.kind == "web.reload"_L1)
        return { tr("J’actualise %1.").arg(name) };
    return { tr("Je ferme %1.").arg(name) };
}

QVariantList WebCapabilities::answerList(const Intent &intent) const
{
    if (intent.kind != "web.list"_L1)
        return {};
    QVariantList rows;
    for (const QVariant &entry : m_gateway.pages()) {
        const QVariantMap page = entry.toMap();
        const QString title = page.value(u"title"_s).toString();
        rows.append(QVariantMap {
            { u"glyph"_s, u"action-search"_s },
            { u"title"_s, title.isEmpty() ? page.value(u"url"_s).toString() : title },
            { u"subtitle"_s, WebLogic::hostName(QUrl(page.value(u"url"_s).toString())) },
            { u"kind"_s, u"spatial.focus"_s },
            { u"value"_s, title },
            { u"ui"_s, QString() },
        });
    }
    if (rows.isEmpty()) {
        rows.append(QVariantMap { { u"glyph"_s, u"action-search"_s }, { u"title"_s, tr("Aucune page web ouverte") },
                                  { u"subtitle"_s, tr("Web") }, { u"kind"_s, QString() }, { u"value"_s, QString() },
                                  { u"ui"_s, QString() } });
    }
    return rows;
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
