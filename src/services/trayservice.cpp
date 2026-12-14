#include "trayservice.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QRegularExpression>
#include <QUrl>
#include <QtEndian>
#include <utility>

namespace
{
const auto WatcherName = QStringLiteral("org.kde.StatusNotifierWatcher");
const auto WatcherPath = QStringLiteral("/StatusNotifierWatcher");
const auto ItemInterface = QStringLiteral("org.kde.StatusNotifierItem");
const auto ItemPath = QStringLiteral("/StatusNotifierItem");
const auto Properties = QStringLiteral("org.freedesktop.DBus.Properties");
const auto MenuInterface = QStringLiteral("com.canonical.dbusmenu");

QUrl iconUrl(const QImage &image)
{
    if (image.isNull())
        return {};
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        return {};
    return QUrl::fromEncoded("data:image/png;base64," + png.toBase64());
}

// Glyphe monochrome (gris/noir/blanc) : à teinter selon le thème clair/sombre
bool isMonochrome(const QImage &source)
{
    if (source.isNull())
        return false;
    const auto image = source.convertToFormat(QImage::Format_ARGB32);
    int opaque = 0;
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(line[x]) < 64)
                continue;
            ++opaque;
            const int hi = qMax(qRed(line[x]), qMax(qGreen(line[x]), qBlue(line[x])));
            const int lo = qMin(qRed(line[x]), qMin(qGreen(line[x]), qBlue(line[x])));
            if (hi - lo > 32)
                return false;
            const int gray = qGray(line[x]);
            if (gray > 110 && gray < 200)
                return false;
        }
    }
    return opaque > 0;
}

QImage readPixmap(const QVariant &value)
{
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentType() != QDBusArgument::ArrayType)
        return {};

    QImage best;
    argument.beginArray();
    while (!argument.atEnd()) {
        int width = 0;
        int height = 0;
        QByteArray pixels;
        argument.beginStructure();
        argument >> width >> height >> pixels;
        argument.endStructure();
        if (width <= 0 || height <= 0 || width > 512 || height > 512
            || width * height * 4 != pixels.size()
            || width * height <= best.width() * best.height()) {
            continue;
        }

        QImage image(width, height, QImage::Format_ARGB32);
        if (image.isNull())
            continue;
        const auto *source = reinterpret_cast<const uchar *>(pixels.constData());
        for (int y = 0; y < height; ++y) {
            auto *line = reinterpret_cast<quint32 *>(image.scanLine(y));
            for (int x = 0; x < width; ++x, source += 4)
                line[x] = qFromBigEndian<quint32>(source);
        }
        best = image;
    }
    argument.endArray();
    return best;
}

QImage readIcon(const QVariantMap &properties, const QString &prefix)
{
    const auto name = properties.value(prefix + QStringLiteral("IconName")).toString();
    const auto themePath = properties.value(QStringLiteral("IconThemePath")).toString();
    QIcon icon;
    if (QDir::isAbsolutePath(name)) {
        icon = QIcon(name);
    } else if (!name.isEmpty()) {
        if (QDir::isAbsolutePath(themePath)) {
            const QDir directory(themePath);
            for (const auto &suffix : {QString{}, QStringLiteral(".png"), QStringLiteral(".svg")}) {
                const auto candidate = directory.filePath(name + suffix);
                if (QFileInfo(candidate).isFile()) {
                    icon = QIcon(candidate);
                    break;
                }
            }
        }
        if (icon.isNull())
            icon = QIcon::fromTheme(name);
    }

    QImage image = icon.pixmap(48, 48).toImage();
    if (image.isNull())
        image = readPixmap(properties.value(prefix + QStringLiteral("IconPixmap")));
    if (image.width() > 48 || image.height() > 48)
        image = image.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return image;
}

QString menuLabel(const QString &text)
{
    QString label;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text[i] == QLatin1Char('_') && i + 1 < text.size()) {
            if (text[i + 1] == QLatin1Char('_'))
                label.append(text[++i]);
        } else {
            label.append(text[i]);
        }
    }
    return label;
}

QVariantList menuEntries(const QDBusArgument &layout)
{
    QVariantList entries;
    if (layout.currentType() != QDBusArgument::StructureType)
        return entries;

    int rootId = 0;
    QVariantMap rootProperties;
    layout.beginStructure();
    layout >> rootId >> rootProperties;
    layout.beginArray();
    while (!layout.atEnd()) {
        QDBusVariant variant;
        layout >> variant;
        const auto node = variant.variant().value<QDBusArgument>();
        if (node.currentType() != QDBusArgument::StructureType)
            continue;
        int id = 0;
        QVariantMap values;
        node.beginStructure();
        node >> id >> values;
        node.asVariant();
        node.endStructure();
        if (!values.value(QStringLiteral("visible"), true).toBool())
            continue;

        const auto label = menuLabel(values.value(QStringLiteral("label")).toString());
        const auto toggle = values.value(QStringLiteral("toggle-type")).toString();
        const bool submenu = values.value(QStringLiteral("children-display")).toString() == QStringLiteral("submenu");
        const bool separator = values.value(QStringLiteral("type")).toString() == QStringLiteral("separator");
        entries.append(QVariantMap{
            {QStringLiteral("id"), id},
            {QStringLiteral("label"), label},
            {QStringLiteral("enabled"), values.value(QStringLiteral("enabled"), true)},
            {QStringLiteral("separator"), separator},
            {QStringLiteral("submenu"), submenu},
            {QStringLiteral("toggle"), toggle},
            {QStringLiteral("checked"), values.value(QStringLiteral("toggle-state")).toInt() == 1}
        });
    }
    layout.endArray();
    layout.endStructure();
    return entries;
}
}

class TrayItem : public QObject
{
    Q_OBJECT

public:
    TrayItem(const QString &id, QDBusConnection bus, QObject *parent)
        : QObject(parent)
        , m_bus(bus)
        , m_service(id.section(QLatin1Char('/'), 0, 0))
        , m_path(id.contains(QLatin1Char('/')) ? id.mid(m_service.size()) : ItemPath)
    {
        for (const char *signal : {"NewTitle", "NewIcon", "NewAttentionIcon", "NewOverlayIcon",
                                   "NewToolTip", "NewStatus", "NewMenu"}) {
            m_bus.connect(m_service, m_path, ItemInterface, QString::fromLatin1(signal),
                          this, SLOT(refresh()));
        }
        m_bus.connect(m_service, m_path, Properties, QStringLiteral("PropertiesChanged"),
                      this, SLOT(refresh()));
    }

    QString service() const { return m_service; }
    QString menuPath() const
    {
        const auto path = m_properties.value(QStringLiteral("Menu")).value<QDBusObjectPath>().path();
        return path == QStringLiteral("/") || path == QStringLiteral("/NO_DBUSMENU") ? QString{} : path;
    }

    bool isMenu() const { return m_properties.value(QStringLiteral("ItemIsMenu")).toBool(); }

    void call(const QString &method, const QVariantList &args)
    {
        auto message = QDBusMessage::createMethodCall(m_service, m_path, ItemInterface, method);
        message.setArguments(args);
        m_bus.asyncCall(message, 2000);
    }

    QVariantMap presentation;

public slots:
    void refresh()
    {
        if (m_inFlight) {
            m_dirty = true;
            return;
        }
        m_inFlight = true;
        auto message = QDBusMessage::createMethodCall(m_service, m_path, Properties, QStringLiteral("GetAll"));
        message << ItemInterface;
        auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 2000), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
            const QDBusPendingReply<QVariantMap> reply = *watcher;
            watcher->deleteLater();
            m_inFlight = false;
            if (reply.isValid()) {
                m_properties = reply.value();
                updatePresentation();
            }
            if (std::exchange(m_dirty, false))
                refresh();
        });
    }

signals:
    void changed();

private:
    void updatePresentation()
    {
        auto title = m_properties.value(QStringLiteral("Title")).toString();
        if (title.isEmpty())
            title = m_properties.value(QStringLiteral("Id"), m_service).toString();
        const auto status = m_properties.value(QStringLiteral("Status")).toString();
        auto icon = status == QStringLiteral("NeedsAttention")
            ? readIcon(m_properties, QStringLiteral("Attention")) : QImage{};
        if (icon.isNull())
            icon = readIcon(m_properties, QString{});
        presentation = {
            {QStringLiteral("title"), title},
            {QStringLiteral("icon"), iconUrl(icon)},
            {QStringLiteral("mono"), isMonochrome(icon)},
            {QStringLiteral("overlay"), iconUrl(readIcon(m_properties, QStringLiteral("Overlay")))},
            {QStringLiteral("passive"), status == QStringLiteral("Passive")},
            {QStringLiteral("attention"), status == QStringLiteral("NeedsAttention")}
        };
        emit changed();
    }

    QDBusConnection m_bus;
    QString m_service;
    QString m_path;
    QVariantMap m_properties;
    bool m_inFlight = false;
    bool m_dirty = false;
};

TrayWatcher::TrayWatcher(QObject *parent)
    : QObject(parent)
{
    m_owners.setConnection(QDBusConnection::sessionBus());
    m_owners.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    connect(&m_owners, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &service, const QString &oldOwner, const QString &) {
        if (oldOwner.isEmpty())
            return;
        m_owners.removeWatchedService(service);
        const auto registered = m_items;
        for (const QString &id : registered) {
            if (id.startsWith(service + QLatin1Char('/'))) {
                m_items.removeAll(id);
                emit StatusNotifierItemUnregistered(id);
            }
        }
    });
}

QStringList TrayWatcher::items() const { return m_items; }

void TrayWatcher::RegisterStatusNotifierItem(const QString &serviceOrPath)
{
    if (!calledFromDBus())
        return;
    const auto caller = message().service();
    const bool hasPath = serviceOrPath.startsWith(QLatin1Char('/'));
    const auto service = hasPath ? caller : serviceOrPath;
    const auto path = hasPath ? serviceOrPath : ItemPath;
    auto *bus = QDBusConnection::sessionBus().interface();
    if (!bus || service.isEmpty())
        return;

    const auto owner = bus->serviceOwner(service).value();
    if (owner.isEmpty())
        return;
    if (owner != caller) {
        // XEmbedSNIProxy exporte ses icônes sur des connexions distinctes.
        const uint callerPid = bus->servicePid(caller).value();
        if (callerPid == 0 || bus->servicePid(owner).value() != callerPid)
            return;
    }

    const auto id = service + path;
    if (m_items.contains(id))
        return;

    m_owners.addWatchedService(service);
    m_items.append(id);
    emit StatusNotifierItemRegistered(id);
}

void TrayWatcher::RegisterStatusNotifierHost(const QString &service)
{
    auto *bus = QDBusConnection::sessionBus().interface();
    if (calledFromDBus() && bus && bus->serviceOwner(service).value() == message().service())
        emit StatusNotifierHostRegistered();
}

TrayService::TrayService(QObject *parent)
    : QObject(parent)
{
}

TrayService::~TrayService()
{
    if (!m_started)
        return;
    if (m_ownsWatcher) {
        m_bus.unregisterService(WatcherName);
        m_bus.unregisterObject(WatcherPath);
    }
    m_bus.unregisterService(m_hostName);
}

void TrayService::start()
{
    if (m_started || !m_bus.isConnected())
        return;
    m_started = true;

    m_hostName = QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid());
    m_bus.registerService(m_hostName);
    m_watcherMonitor.setConnection(m_bus);
    m_watcherMonitor.addWatchedService(WatcherName);
    m_watcherMonitor.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    connect(&m_watcherMonitor, &QDBusServiceWatcher::serviceOwnerChanged,
            this, &TrayService::attachWatcher);
    m_bus.connect(WatcherName, WatcherPath, WatcherName, QStringLiteral("StatusNotifierItemRegistered"),
                  this, SLOT(addItem(QString)));
    m_bus.connect(WatcherName, WatcherPath, WatcherName, QStringLiteral("StatusNotifierItemUnregistered"),
                  this, SLOT(removeItem(QString)));
    attachWatcher();
}

void TrayService::attachWatcher()
{
    auto *bus = m_bus.interface();
    if (!bus)
        return;

    auto owner = bus->serviceOwner(WatcherName).value();
    if (owner.isEmpty() && m_bus.registerObject(WatcherPath, &m_localWatcher, QDBusConnection::ExportScriptableContents)) {
        m_ownsWatcher = m_bus.registerService(WatcherName);
        if (!m_ownsWatcher)
            m_bus.unregisterObject(WatcherPath);
        owner = bus->serviceOwner(WatcherName).value();
    }
    if (owner == m_watcherOwner)
        return;

    m_watcherOwner = owner;
    const auto previous = m_order;
    for (const auto &id : previous)
        removeItem(id);
    if (owner.isEmpty())
        return;

    auto registration = QDBusMessage::createMethodCall(owner, WatcherPath, WatcherName,
                                                       QStringLiteral("RegisterStatusNotifierHost"));
    registration << m_hostName;
    m_bus.asyncCall(registration, 2000);

    auto message = QDBusMessage::createMethodCall(owner, WatcherPath, Properties, QStringLiteral("Get"));
    message << WatcherName << QStringLiteral("RegisteredStatusNotifierItems");
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 2000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, owner, watcher]() {
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        watcher->deleteLater();
        if (owner == m_watcherOwner && reply.isValid()) {
            for (const auto &id : reply.value().variant().toStringList())
                addItem(id);
        }
    });
}

void TrayService::addItem(const QString &id)
{
    if (id.isEmpty() || m_items.contains(id))
        return;

    auto *item = new TrayItem(id, m_bus, this);
    m_items.insert(id, item);
    m_order.append(id);
    connect(item, &TrayItem::changed, this, &TrayService::itemsChanged);
    item->refresh();
}

void TrayService::removeItem(const QString &id)
{
    auto *item = m_items.take(id);
    if (!item)
        return;

    if (m_menuItem == item)
        closeMenu();
    m_order.removeAll(id);
    delete item;
    emit itemsChanged();
}

QVariantList TrayService::items() const
{
    QVariantList result;
    for (const auto &id : m_order) {
        auto data = m_items.value(id)->presentation;
        if (!data.isEmpty()) {
            data.insert(QStringLiteral("id"), id);
            data.insert(QStringLiteral("isMenu"), m_items.value(id)->isMenu());
            result.append(data);
        }
    }
    return result;
}

void TrayService::activate(const QString &itemId, const QPoint &position)
{
    auto *item = m_items.value(itemId);
    if (!item)
        return;
    if (item->isMenu())
        openMenu(itemId, position);
    else
        item->call(QStringLiteral("Activate"), {position.x(), position.y()});
}

void TrayService::secondaryActivate(const QString &itemId, const QPoint &position)
{
    if (auto *item = m_items.value(itemId))
        item->call(QStringLiteral("SecondaryActivate"), {position.x(), position.y()});
}

void TrayService::scroll(const QString &itemId, int delta, const QString &direction)
{
    if (auto *item = m_items.value(itemId))
        item->call(QStringLiteral("Scroll"), {delta, direction});
}

void TrayService::openMenu(const QString &itemId, const QPoint &position)
{
    closeMenu();
    auto *item = m_items.value(itemId);
    if (!item)
        return;
    if (item->menuPath().isEmpty()) {
        item->call(QStringLiteral("ContextMenu"), {position.x(), position.y()});
        return;
    }

    setMenuPath(item);
    m_menuPosition = position;
    m_menuTitle = item->presentation.value(QStringLiteral("title")).toString();
    m_menuStack = {0};
    readMenu(0);
}

int TrayService::quitEntry(const QVariantList &entries)
{
    // Les applications traduisent leur menu : la langue est la leur
    static const QRegularExpression words(
        QStringLiteral("\\b(quit|quitter|exit|beenden|salir|sair|esci|afsluiten|выход|выйти)\\b"
                       "|終了|退出|結束|종료"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    // Depuis le bas : « Quitter » ferme le menu, et un jeu récent de Steam
    // peut avoir « Exit » dans son nom
    for (qsizetype i = entries.size() - 1; i >= 0; --i) {
        const auto entry = entries[i].toMap();
        if (entry.value(QStringLiteral("enabled")).toBool()
            && !entry.value(QStringLiteral("separator")).toBool()
            && !entry.value(QStringLiteral("submenu")).toBool()
            && words.match(entry.value(QStringLiteral("label")).toString()).hasMatch())
            return entry.value(QStringLiteral("id")).toInt();
    }
    return -1;
}

void TrayService::quit(const QString &itemId)
{
    auto *item = m_items.value(itemId);
    if (!item)
        return;
    const auto service = item->service();
    const auto path = item->menuPath();
    if (path.isEmpty()) {
        emit quitMissing(itemId);
        return;
    }

    auto about = QDBusMessage::createMethodCall(service, path, MenuInterface, QStringLiteral("AboutToShow"));
    about << 0;
    auto *shown = new QDBusPendingCallWatcher(m_bus.asyncCall(about, 500), this);
    connect(shown, &QDBusPendingCallWatcher::finished, this, [this, shown, itemId, service, path]() {
        shown->deleteLater();
        auto layout = QDBusMessage::createMethodCall(service, path, MenuInterface, QStringLiteral("GetLayout"));
        layout << 0 << 1 << QStringList{};
        auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(layout, 1500), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, itemId, service, path]() {
            const auto reply = watcher->reply();
            watcher->deleteLater();
            const auto args = reply.arguments();
            const int id = reply.type() == QDBusMessage::ErrorMessage || args.size() < 2
                ? -1 : quitEntry(menuEntries(args[1].value<QDBusArgument>()));
            if (id < 0) {
                emit quitMissing(itemId);
                return;
            }
            auto event = QDBusMessage::createMethodCall(service, path, MenuInterface, QStringLiteral("Event"));
            event << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(0)) << 0u;
            m_bus.asyncCall(event, 1500);
        });
    });
}

void TrayService::setMenuPath(TrayItem *item)
{
    if (m_menuItem) {
        m_bus.disconnect(m_menuItem->service(), m_menuPath, MenuInterface,
                         QStringLiteral("LayoutUpdated"), this, SLOT(menuLayoutChanged()));
        m_bus.disconnect(m_menuItem->service(), m_menuPath, MenuInterface,
                         QStringLiteral("ItemsPropertiesUpdated"), this, SLOT(menuLayoutChanged()));
    }
    m_menuItem = item;
    m_menuPath = item ? item->menuPath() : QString{};
    if (item) {
        m_bus.connect(item->service(), m_menuPath, MenuInterface, QStringLiteral("LayoutUpdated"),
                      this, SLOT(menuLayoutChanged()));
        m_bus.connect(item->service(), m_menuPath, MenuInterface, QStringLiteral("ItemsPropertiesUpdated"),
                      this, SLOT(menuLayoutChanged()));
    }
}

void TrayService::readMenu(int parentId)
{
    const auto request = ++m_menuRequest;
    auto message = QDBusMessage::createMethodCall(m_menuItem->service(), m_menuPath, MenuInterface,
                                                  QStringLiteral("AboutToShow"));
    message << parentId;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 500), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, request]() {
        watcher->deleteLater();
        if (request == m_menuRequest && m_menuItem)
            getMenuLayout();
    });
}

void TrayService::getMenuLayout()
{
    if (!m_menuItem || m_menuStack.isEmpty())
        return;
    const auto request = ++m_menuRequest;
    auto message = QDBusMessage::createMethodCall(m_menuItem->service(), m_menuPath, MenuInterface,
                                                  QStringLiteral("GetLayout"));
    message << m_menuStack.constLast() << 1 << QStringList{};
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 1500), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, request]() {
        const auto reply = watcher->reply();
        watcher->deleteLater();
        if (request != m_menuRequest || !m_menuItem)
            return;
        const auto args = reply.arguments();
        if (reply.type() == QDBusMessage::ErrorMessage || args.size() < 2) {
            m_menuItem->call(QStringLiteral("ContextMenu"), {m_menuPosition.x(), m_menuPosition.y()});
            closeMenu();
            return;
        }
        m_menu = menuEntries(args[1].value<QDBusArgument>());
        emit menuChanged();
        emit menuOpened();
    });
}

void TrayService::menuLayoutChanged()
{
    getMenuLayout();
}

void TrayService::selectMenuEntry(int id, bool hasChildren, uint timestamp)
{
    if (!m_menuItem)
        return;
    if (hasChildren) {
        m_menuStack.append(id);
        readMenu(id);
        return;
    }

    auto message = QDBusMessage::createMethodCall(m_menuItem->service(), m_menuPath, MenuInterface,
                                                  QStringLiteral("Event"));
    message << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(0)) << timestamp;
    m_bus.asyncCall(message, 1500);
    closeMenu();
}

void TrayService::menuBack()
{
    if (m_menuStack.size() <= 1)
        return;
    m_menuStack.removeLast();
    readMenu(m_menuStack.constLast());
}

void TrayService::closeMenu()
{
    ++m_menuRequest;
    if (!m_menuItem)
        return;

    setMenuPath(nullptr);
    m_menu.clear();
    m_menuStack.clear();
    m_menuTitle.clear();
    emit menuChanged();
    emit menuClosed();
}

#include "trayservice.moc"
