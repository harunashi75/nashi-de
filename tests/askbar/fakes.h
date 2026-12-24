#pragma once

// Les objets du bureau dont la barre « Demande » se sert, remplacés pour les
// tests : mêmes noms et mêmes membres que les vrais (voir src/qmlsingletons.h),
// sans toucher au système. Chaque appel est noté dans TestLog, que les tests
// QML relisent. IntentEngine et NashiCore, eux, sont les vrais.

#include "nashicore.h"
#include "intentengine.h"
#include "linewords.h"
#include "qmlsingleton.h"

#include <QAbstractListModel>
#include <QObject>
#include <QPointF>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Ce que les faux objets ont reçu, dans l'ordre : « PowerControl.lock »,
// « AppLauncher.launch org.nashi.Files »…
class TestLog : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QStringList calls READ calls NOTIFY changed)

public:
    static TestLog *instance();
    static TestLog *create(QQmlEngine *, QJSEngine *);
    static void add(const QString &call);

    QStringList calls() const { return m_calls; }
    Q_INVOKABLE void clear();
    // Le dernier appel, vide s'il n'y en a pas
    Q_INVOKABLE QString last() const { return m_calls.isEmpty() ? QString() : m_calls.last(); }

signals:
    void changed();

private:
    // Une seule liste, celle de instance() : QML passe par create()
    TestLog() = default;

    QStringList m_calls;
};

class FakePowerControl : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(PowerControl)
    QML_SINGLETON
    Q_PROPERTY(bool canLock READ yes CONSTANT)
    Q_PROPERTY(bool canSuspend READ yes CONSTANT)
    Q_PROPERTY(bool canHibernate READ yes CONSTANT)
    Q_PROPERTY(bool canReboot READ yes CONSTANT)
    Q_PROPERTY(bool canPowerOff READ yes CONSTANT)

public:
    bool yes() const { return true; }
    Q_INVOKABLE void lock() { TestLog::add(QStringLiteral("PowerControl.lock")); }
    Q_INVOKABLE void suspend() { TestLog::add(QStringLiteral("PowerControl.suspend")); }
    Q_INVOKABLE void hibernate() { TestLog::add(QStringLiteral("PowerControl.hibernate")); }
    Q_INVOKABLE void logout() { TestLog::add(QStringLiteral("PowerControl.logout")); }
    Q_INVOKABLE void reboot() { TestLog::add(QStringLiteral("PowerControl.reboot")); }
    Q_INVOKABLE void powerOff() { TestLog::add(QStringLiteral("PowerControl.powerOff")); }
};

class FakeAppLauncher : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AppLauncher)
    QML_SINGLETON

public:
    Q_INVOKABLE void launch(const QString &desktopId) { TestLog::add(QStringLiteral("AppLauncher.launch ") + desktopId); }
    Q_INVOKABLE void openFile(const QString &path) { TestLog::add(QStringLiteral("AppLauncher.openFile ") + path); }
    Q_INVOKABLE void openSettings(const QString &page) { TestLog::add(QStringLiteral("AppLauncher.openSettings ") + page); }
    Q_INVOKABLE void copyText(const QString &text) { TestLog::add(QStringLiteral("AppLauncher.copyText ") + text); }
    Q_INVOKABLE void showDesktop() { TestLog::add(QStringLiteral("AppLauncher.showDesktop")); }
    Q_INVOKABLE void toggleOverview() { TestLog::add(QStringLiteral("AppLauncher.toggleOverview")); }
};

// Airi : ce qui lui est confié. « awaiting » se règle depuis le test
class FakeAiriRemote : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AiriRemote)
    QML_SINGLETON
    Q_PROPERTY(bool awaiting MEMBER m_awaiting NOTIFY changed)
    Q_PROPERTY(QString asked MEMBER m_asked NOTIFY changed)
    Q_PROPERTY(QString reply MEMBER m_reply NOTIFY changed)

public:
    Q_INVOKABLE void ask(const QString &text)
    {
        TestLog::add(QStringLiteral("AiriRemote.ask ") + text);
        m_asked = text;
        emit changed();
    }
    Q_INVOKABLE void clear()
    {
        m_asked.clear();
        m_reply.clear();
        emit changed();
    }

signals:
    void changed();
    void opened();

private:
    bool m_awaiting = false;
    QString m_asked;
    QString m_reply;
};

// Espaces de travail : réglables depuis le test
class FakeWorkspaceControl : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(WorkspaceControl)
    QML_SINGLETON
    Q_PROPERTY(QStringList names MEMBER m_names NOTIFY changed)
    Q_PROPERTY(QStringList desktopIds MEMBER m_ids NOTIFY changed)
    Q_PROPERTY(int currentIndex MEMBER m_current NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QString currentName READ currentName NOTIFY changed)

public:
    int count() const { return int(m_names.size()); }
    QString currentName() const { return m_names.value(m_current); }
    Q_INVOKABLE void activate(int index) { TestLog::add(QStringLiteral("WorkspaceControl.activate %1").arg(index)); }

signals:
    void changed();

private:
    QStringList m_names { QStringLiteral("Bureau") };
    QStringList m_ids { QStringLiteral("d1") };
    int m_current = 0;
};

// Calculs et fichiers : le calcul vient du vrai moteur (QJSEngine) seulement
// pour des chiffres et des opérateurs ; les fichiers se règlent depuis le test
class FakeLauncherSearch : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(LauncherSearch)
    QML_SINGLETON
    // { path, name, folder, isDir }
    Q_PROPERTY(QVariantList files MEMBER m_files NOTIFY filesChanged)
    Q_PROPERTY(bool searchingFiles READ no CONSTANT)

public:
    bool no() const { return false; }
    Q_INVOKABLE QString calculate(const QString &text) const;
    Q_INVOKABLE void searchFiles(const QString &text) { m_lastSearch = text; }

signals:
    void filesChanged();

private:
    QVariantList m_files;
    QString m_lastSearch;
};

class FakeNightLightSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(NightLightSettings)
    QML_SINGLETON
    Q_PROPERTY(bool available READ yes CONSTANT)
    Q_PROPERTY(bool active MEMBER m_active NOTIFY changed)

public:
    bool yes() const { return true; }
    Q_INVOKABLE void refresh() {}
    Q_INVOKABLE void setNow(bool on)
    {
        TestLog::add(QStringLiteral("NightLightSettings.setNow %1").arg(on ? QStringLiteral("true") : QStringLiteral("false")));
        m_active = on;
        emit changed();
    }

signals:
    void changed();

private:
    bool m_active = false;
};

class FakeBluetoothControl : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(BluetoothControl)
    QML_SINGLETON
    Q_PROPERTY(bool bluetoothAvailable READ yes CONSTANT)
    Q_PROPERTY(bool bluetoothEnabled MEMBER m_enabled NOTIFY changed)

public:
    bool yes() const { return true; }
    Q_INVOKABLE void toggleBluetooth()
    {
        TestLog::add(QStringLiteral("BluetoothControl.toggleBluetooth"));
        m_enabled = !m_enabled;
        emit changed();
    }

signals:
    void changed();

private:
    bool m_enabled = false;
};

class FakeTaskManager : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(TaskManager)
    QML_SINGLETON
    Q_PROPERTY(QVariantList windows MEMBER m_windows NOTIFY changed)

signals:
    void changed();

private:
    QVariantList m_windows;
};

class FakeBusyProcess : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(BusyProcess)
    QML_SINGLETON
    Q_PROPERTY(bool active MEMBER m_active NOTIFY changed)

signals:
    void changed();

private:
    bool m_active = false;
};

// Toutes les applications, par catégorie (vide ici) et les récentes
class FakeAppListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AppListModel)
    QML_SINGLETON

public:
    int rowCount(const QModelIndex & = {}) const override { return 0; }
    QVariant data(const QModelIndex &, int) const override { return {}; }
    Q_INVOKABLE QVariantList recentApplications() const { return {}; }
    Q_INVOKABLE QVariantList sections() const { return {}; }
};

// Les applications trouvées par le texte tapé : trois applications connues
class FakeAppFilterModel : public QAbstractListModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AppFilterModel)
    QML_SINGLETON
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

public:
    enum Roles { DesktopId = Qt::UserRole + 1, AppName, AppIcon };

    FakeAppFilterModel();

    int rowCount(const QModelIndex & = {}) const override { return int(m_shown.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const { return m_search; }
    void setSearchText(const QString &text);

signals:
    void searchTextChanged();

private:
    struct App {
        QString id;
        QString name;
    };
    QList<App> m_all;
    QList<App> m_shown;
    QString m_search;
};

// La zone de notification : deux applications, et le menu de la seconde
class FakeTrayService : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(TrayService)
    QML_SINGLETON
    Q_PROPERTY(QVariantList items MEMBER m_items NOTIFY changed)
    Q_PROPERTY(QVariantList menu MEMBER m_menu NOTIFY changed)
    Q_PROPERTY(bool menuHasParent READ no CONSTANT)

public:
    bool no() const { return false; }
    Q_INVOKABLE void openMenu(const QString &id, const QPointF &) { TestLog::add(QStringLiteral("TrayService.openMenu ") + id); }
    Q_INVOKABLE void activate(const QString &id, const QPointF &) { TestLog::add(QStringLiteral("TrayService.activate ") + id); }
    Q_INVOKABLE void quit(const QString &id) { TestLog::add(QStringLiteral("TrayService.quit ") + id); }
    Q_INVOKABLE void selectMenuEntry(int id, bool, int) { TestLog::add(QStringLiteral("TrayService.selectMenuEntry %1").arg(id)); }
    Q_INVOKABLE void menuBack() { TestLog::add(QStringLiteral("TrayService.menuBack")); }
    Q_INVOKABLE void closeMenu() { TestLog::add(QStringLiteral("TrayService.closeMenu")); }

signals:
    void changed();
    void quitMissing(const QString &itemId);

private:
    QVariantList m_items;
    QVariantList m_menu;
};

class FakeClipboardHistory : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ClipboardHistory)
    QML_SINGLETON
    Q_PROPERTY(QVariantList entries MEMBER m_entries NOTIFY changed)

public:
    Q_INVOKABLE void restore(int id) { TestLog::add(QStringLiteral("ClipboardHistory.restore %1").arg(id)); }

signals:
    void changed();

private:
    QVariantList m_entries;
};

class FakeNotificationManager : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(NotificationManager)
    QML_SINGLETON

public:
    Q_INVOKABLE void invokeAction(int id, const QString &key) { TestLog::add(QStringLiteral("NotificationManager.invokeAction %1 %2").arg(id).arg(key)); }
    Q_INVOKABLE void markAsRead(int id) { TestLog::add(QStringLiteral("NotificationManager.markAsRead %1").arg(id)); }
    Q_INVOKABLE void markAllAsRead() { TestLog::add(QStringLiteral("NotificationManager.markAllAsRead")); }
};

// La vraie LineWords
struct LineWordsForeign
{
    Q_GADGET
    QML_FOREIGN(LineWords)
    QML_SINGLETON
    QML_NAMED_ELEMENT(LineWords)
};

// Les vrais IntentEngine et NashiCore, créés par la mise en place du test
struct IntentEngineSingleton : QmlSingleton<IntentEngine>
{
    Q_GADGET
    QML_FOREIGN(IntentEngine)
    QML_SINGLETON
    QML_NAMED_ELEMENT(IntentEngine)
};

struct NashiCoreSingleton : QmlSingleton<Core::NashiCore>
{
    Q_GADGET
    QML_FOREIGN(Core::NashiCore)
    QML_SINGLETON
    QML_NAMED_ELEMENT(NashiCore)
};
