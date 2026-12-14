#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QVariantList>

class TrayWatcher : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ items)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hasHost)
    Q_PROPERTY(int ProtocolVersion READ version)

public:
    explicit TrayWatcher(QObject *parent = nullptr);

    QStringList items() const;
    bool hasHost() const { return true; }
    int version() const { return 0; }

public slots:
    Q_SCRIPTABLE void RegisterStatusNotifierItem(const QString &serviceOrPath);
    Q_SCRIPTABLE void RegisterStatusNotifierHost(const QString &service);

signals:
    Q_SCRIPTABLE void StatusNotifierItemRegistered(const QString &item);
    Q_SCRIPTABLE void StatusNotifierItemUnregistered(const QString &item);
    Q_SCRIPTABLE void StatusNotifierHostRegistered();

private:
    QDBusServiceWatcher m_owners;
    QStringList m_items;
};

class TrayItem;

class TrayService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(QVariantList menu READ menu NOTIFY menuChanged)
    Q_PROPERTY(QString menuTitle READ menuTitle NOTIFY menuChanged)
    Q_PROPERTY(bool menuHasParent READ menuHasParent NOTIFY menuChanged)

public:
    explicit TrayService(QObject *parent = nullptr);
    ~TrayService() override;
    void start();

    QVariantList items() const;
    QVariantList menu() const { return m_menu; }
    QString menuTitle() const { return m_menuTitle; }
    bool menuHasParent() const { return m_menuStack.size() > 1; }

    Q_INVOKABLE void activate(const QString &itemId, const QPoint &position);
    Q_INVOKABLE void secondaryActivate(const QString &itemId, const QPoint &position);
    Q_INVOKABLE void scroll(const QString &itemId, int delta, const QString &direction);
    Q_INVOKABLE void openMenu(const QString &itemId, const QPoint &position);
    Q_INVOKABLE void selectMenuEntry(int id, bool hasChildren, uint timestamp);
    Q_INVOKABLE void menuBack();
    Q_INVOKABLE void closeMenu();
    // Choisit « Quitter » dans le menu de l'application ; sans cette entrée,
    // quitMissing() laisse l'interface montrer le menu
    Q_INVOKABLE void quit(const QString &itemId);
    // L'entrée « Quitter » d'un menu, dans la langue de l'application ; -1 sinon
    static int quitEntry(const QVariantList &entries);

signals:
    void itemsChanged();
    void menuChanged();
    void menuOpened();
    void menuClosed();
    void quitMissing(const QString &itemId);

private slots:
    void addItem(const QString &id);
    void removeItem(const QString &id);
    void menuLayoutChanged();

private:
    void attachWatcher();
    void getMenuLayout();
    void setMenuPath(TrayItem *item);
    void readMenu(int parentId);

    QDBusConnection m_bus = QDBusConnection::sessionBus();
    QDBusServiceWatcher m_watcherMonitor;
    TrayWatcher m_localWatcher;
    QString m_hostName;
    QString m_watcherOwner;
    QStringList m_order;
    QHash<QString, TrayItem *> m_items;
    QPointer<TrayItem> m_menuItem;
    QString m_menuPath;
    QString m_menuTitle;
    QPoint m_menuPosition;
    QList<int> m_menuStack;
    QVariantList m_menu;
    quint64 m_menuRequest = 0;
    bool m_ownsWatcher = false;
    bool m_started = false;
};
