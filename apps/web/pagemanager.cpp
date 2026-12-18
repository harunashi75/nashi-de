#include "pagemanager.h"

#include <QCoreApplication>
#include <QTimer>
#include "downloads.h"

#include "weblogic.h"

#include <QDBusConnection>
#include <QQmlComponent>
#include <QQuickWindow>
#include <QtWebEngineQuick/QQuickWebEngineProfile>

using namespace Qt::StringLiterals;

PageManager::PageManager(QQmlEngine *engine, QQuickWebEngineProfile *profile, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_profile(profile)
{
}

bool PageManager::publish()
{
    auto bus = QDBusConnection::sessionBus();
    return bus.registerObject(QLatin1String(Path), this, QDBusConnection::ExportAllSlots)
        && bus.registerService(QLatin1String(Name));
}

void PageManager::prune()
{
    m_pages.removeIf([](const QPointer<QQuickWindow> &page) { return page.isNull(); });
}

int PageManager::pageCount() const
{
    int count = 0;
    for (const auto &page : m_pages)
        count += !page.isNull();
    return count;
}

QString PageManager::open(const QUrl &url, int scroll)
{
    if (!WebLogic::isOpenable(url))
        return {};
    QQuickWindow *window = create(url, {}, true, scroll);
    return window ? window->property("pageId").toString() : QString();
}

QObject *PageManager::openPopup(const QRect &geometry, bool background)
{
    return create({}, geometry, !background);
}

QQuickWindow *PageManager::create(const QUrl &url, const QRect &geometry, bool activate, int scroll)
{
    QQmlComponent component(m_engine, u"NashiWeb"_s, u"Page"_s);
    const QString id = u"page-%1"_s.arg(m_next++);
    QObject *object = component.createWithInitialProperties({
        { u"pageId"_s, id },
        { u"manager"_s, QVariant::fromValue<QObject *>(this) },
        { u"profile"_s, QVariant::fromValue(m_profile) },
        { u"startUrl"_s, url },
        { u"restoreScroll"_s, scroll },
    });
    auto *window = qobject_cast<QQuickWindow *>(object);
    if (!window) {
        qWarning() << "Nashi Web :" << component.errorString();
        delete object;
        return nullptr;
    }
    // Le moteur QML ne doit pas la détruire : elle vit jusqu'à sa fermeture
    QQmlEngine::setObjectOwnership(window, QQmlEngine::CppOwnership);
    // La fenêtre appartient à la page : elle disparaît quand on la ferme
    window->setProperty("pageId", id);
    window->setFlag(Qt::WindowDoesNotAcceptFocus, false);
    // Une fenêtre de connexion garde la taille que la page demande
    if (geometry.width() > 0 && geometry.height() > 0)
        window->resize(geometry.size());
    connect(window, &QQuickWindow::closing, this, [this, window] {
        window->deleteLater();
        QMetaObject::invokeMethod(this, [this] { prune(); emit pagesChanged(); }, Qt::QueuedConnection);
    });
    connect(window, &QObject::destroyed, this, [this] { prune(); emit pagesChanged(); });
    m_pages.append(window);
    window->show();
    if (activate) {
        window->raise();
        window->requestActivate();
    }
    emit pagesChanged();
    return window;
}

QUrl PageManager::addressFor(const QString &text) const
{
    const QUrl url = WebLogic::resolve(text.trimmed());
    return url.isValid() && WebLogic::isOpenable(url) ? url : WebLogic::searchUrl(text);
}

QString PageManager::hostName(const QUrl &url) const
{
    return WebLogic::hostName(url);
}

void PageManager::watchDownloads(Downloads *downloads)
{
    m_downloads = downloads;
    connect(downloads, &Downloads::activeChanged, this, &PageManager::downloadingChanged);
}

int PageManager::downloading() const
{
    return m_downloads ? m_downloads->active() : 0;
}

QString PageManager::Open(const QString &url)
{
    return open(QUrl(url));
}

QString PageManager::OpenAt(const QString &url, int scroll)
{
    return open(QUrl(url), scroll);
}

QString PageManager::Search(const QString &query)
{
    return query.simplified().isEmpty() ? QString() : open(WebLogic::searchUrl(query));
}

QQuickWindow *PageManager::find(const QString &target) const
{
    if (target.trimmed().isEmpty()) {
        // La page au premier plan, sinon la dernière ouverte
        QQuickWindow *last = nullptr;
        for (const auto &page : m_pages) {
            if (page.isNull())
                continue;
            if (page->isActive())
                return page;
            last = page;
        }
        return last;
    }
    // La plus récente d'abord
    for (auto it = m_pages.crbegin(); it != m_pages.crend(); ++it) {
        QQuickWindow *page = it->data();
        if (page && WebLogic::pageMatches(page->title(), page->property("url").toUrl(), target))
            return page;
    }
    return nullptr;
}

bool PageManager::Back(const QString &target)
{
    QQuickWindow *page = find(target);
    return page && QMetaObject::invokeMethod(page, "goBack");
}

bool PageManager::Forward(const QString &target)
{
    QQuickWindow *page = find(target);
    return page && QMetaObject::invokeMethod(page, "goForward");
}

bool PageManager::Reload(const QString &target)
{
    QQuickWindow *page = find(target);
    return page && QMetaObject::invokeMethod(page, "reloadPage");
}

bool PageManager::Close(const QString &target)
{
    QQuickWindow *page = find(target);
    return page && page->close();
}

QVariantList PageManager::Pages()
{
    QVariantList list;
    for (const auto &page : m_pages) {
        if (page.isNull())
            continue;
        list.append(QVariantMap {
            { u"id"_s, page->property("pageId") },
            { u"title"_s, page->title() },
            { u"url"_s, page->property("url").toUrl().toString() },
            { u"scroll"_s, page->property("scrollY") },
            { u"active"_s, page->isActive() },
        });
    }
    return list;
}

void PageManager::Quit()
{
    QTimer::singleShot(0, qApp, &QCoreApplication::quit);
}
