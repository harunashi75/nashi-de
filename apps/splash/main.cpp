// L'écran de chargement de Nashi, de la connexion jusqu'au bureau (lancé par
// nashi-session-run). « --render-boot <dossier> » écrit à la place les images
// de l'anneau pour l'écran de démarrage (data/plymouth) : c'est la même scène.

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
constexpr int Shortest = 3000;
constexpr int Longest = 20000;
constexpr int Settle = 700;
constexpr int Fade = 650;

// Les images de Plymouth : celles de nashi.script
constexpr int Frames = 32;
constexpr int RingSize = 520;
constexpr int FlareSize = 220;

// De la lumière sur du noir à une image transparente, aux nuances un peu
// réduites pour que l'initramfs reste léger
QImage transparent(const QImage &light)
{
    QImage result(light.size(), QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < light.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(result.scanLine(y));
        for (int x = 0; x < light.width(); ++x) {
            const QRgb pixel = light.pixel(x, y);
            const int red = qRed(pixel) & ~7, green = qGreen(pixel) & ~7, blue = qBlue(pixel) & ~7;
            line[x] = qRgba(red, green, blue, qMax(red, qMax(green, blue)));
        }
    }
    return result;
}

bool render(const QString &directory)
{
    QQuickView view;
    view.setColor(Qt::black);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setSource(QUrl(u"qrc:/qt/qml/NashiSplash/qml/AiriEnergy.qml"_s));
    QQuickItem *energy = view.rootObject();
    if (!energy)
        return false;

    const auto shot = [&](int size, const QString &name) {
        view.resize(size, size);
        energy->setSize(QSizeF(size, size));
        QCoreApplication::processEvents();
        const QImage image = view.grabWindow();
        // Sans carte graphique, le shader ne dessine rien
        QImage black(image.size(), image.format());
        black.fill(Qt::black);
        if (image.isNull() || image == black) {
            qWarning("nashi-splash : rien à exporter, il faut une carte graphique et un écran (session Wayland)");
            return false;
        }
        return transparent(image).save(directory + u'/' + name, "png", 0);
    };

    view.resize(RingSize, RingSize);
    view.show();
    energy->setProperty("accent", QColor(u"#c5b5ff"_s));
    energy->setProperty("mode", 1);
    for (int i = 0; i < Frames; ++i) {
        energy->setProperty("time", double(i) / Frames);
        if (!shot(RingSize, u"energy%1.png"_s.arg(i)))
            return false;
    }
    energy->setProperty("mode", 2);
    return shot(FlareSize, u"flare.png"_s);
}

}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"nashi-splash"_s);
    app.setOrganizationName(u"Nashi"_s);
    app.setDesktopFileName(u"org.nashi.Splash"_s);

    const QStringList arguments = app.arguments();
    if (arguments.size() == 3 && arguments.at(1) == "--render-boot"_L1)
        return render(arguments.at(2)) ? 0 : 1;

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
