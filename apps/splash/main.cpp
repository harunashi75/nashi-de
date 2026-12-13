// L'écran de chargement de Nashi, de la connexion jusqu'au bureau (lancé par
// nashi-session-run).

#include "translations.h"

#include <LayerShellQt/Window>

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusServiceWatcher>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QQmlError>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QSettings>
#include <QTimer>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

namespace {

// Le bureau le prend quand ses fenêtres sont là (src/main.cpp)
const auto ReadyName = u"org.nashi.ShellReady"_s;
// Assez longtemps pour ne pas clignoter, jamais assez pour bloquer
constexpr int Shortest = 3600;
constexpr int Longest = 20000;
constexpr int Settle = 700;
constexpr int Fade = 1600;

}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-splash"_s);
    app.setOrganizationName(u"Nashi"_s);
    app.setDesktopFileName(u"org.nashi.Splash"_s);

    Nashi::loadTranslations(app, u"nashi-splash"_s);

    if (!QSettings(u"Nashi"_s, u"NashiDesktop"_s).value(u"session/splash"_s, true).toBool())
        return 0;

    QList<QQuickView *> views;
    for (QScreen *screen : app.screens()) {
        auto *view = new QQuickView;
        view->setTitle(u"Nashi Splash"_s);
        view->setFlags(Qt::Window | Qt::FramelessWindowHint);
        view->setColor(Qt::transparent);
        view->setScreen(screen);
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->resize(screen->size());
        if (auto *surface = LayerShellQt::Window::get(view)) {
            surface->setScreen(screen);
            surface->setScope(u"nashi-splash"_s);
            surface->setLayer(LayerShellQt::Window::LayerOverlay);
            surface->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop
                | LayerShellQt::Window::AnchorBottom | LayerShellQt::Window::AnchorLeft
                | LayerShellQt::Window::AnchorRight));
            surface->setExclusiveZone(-1);
            surface->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        }
        view->setSource(QUrl(u"qrc:/qt/qml/NashiSplash/qml/Splash.qml"_s));
        if (!view->rootObject())
            return 1;
        view->show();
        views.append(view);
    }

    QElapsedTimer shown;
    shown.start();
    bool leaving = false;
    const auto leave = [&] {
        if (leaving)
            return;
        leaving = true;
        for (QQuickView *view : std::as_const(views))
            view->rootObject()->setProperty("leaving", true);
        QTimer::singleShot(Fade, &app, &QCoreApplication::quit);
    };
    const auto ready = [&] {
        QTimer::singleShot(qMax<qint64>(Settle, Shortest - shown.elapsed()), &app, leave);
    };
    const QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusServiceWatcher watcher(ReadyName, bus, QDBusServiceWatcher::WatchForRegistration);
    QObject::connect(&watcher, &QDBusServiceWatcher::serviceRegistered, &app, ready);
    if (bus.interface() && bus.interface()->isServiceRegistered(ReadyName))
        ready();
    QTimer::singleShot(Longest, &app, leave);

    const int result = app.exec();
    qDeleteAll(views);
    return result;
}
