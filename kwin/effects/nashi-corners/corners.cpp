#include "corners.h"

#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <scene/borderradius.h>
#include <scene/windowitem.h>
#include <window.h>

#include "accents.h"

#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPalette>
#include <QSettings>

using namespace KWin;

CornersEffect::CornersEffect()
{
    connect(effects, &EffectsHandler::windowAdded, this, &CornersEffect::follow);
    const auto windows = effects->stackingOrder();
    for (EffectWindow *window : windows)
        follow(window);

    // L'accent choisi dans Réglages. Le fichier est remplacé à chaque
    // écriture : c'est son dossier qu'on surveille
    const QString settingsDir = QFileInfo(QSettings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop")).fileName()).absolutePath();
    QDir().mkpath(settingsDir);
    m_settings.addPath(settingsDir);
    connect(&m_settings, &QFileSystemWatcher::directoryChanged, this, &CornersEffect::readAccent);
    qApp->installEventFilter(this);
    readAccent();

    connect(effects, &EffectsHandler::windowActivated, this, &CornersEffect::activated);
    connect(effects, &EffectsHandler::desktopChanged, this, &CornersEffect::updateOutline);
    activated(effects->activeWindow());
}

CornersEffect::~CornersEffect()
{
    removeOutline();
    for (Window *window : std::as_const(m_rounded))
        window->setBorderRadius(BorderRadius());
}

bool CornersEffect::supported()
{
    return effects->isOpenGLCompositing();
}

void CornersEffect::follow(EffectWindow *effectWindow)
{
    Window *window = effectWindow ? effectWindow->window() : nullptr;
    if (!window || window->isDeleted())
        return;
    const auto again = [this, window] { update(window); };
    connect(window, &Window::decorationChanged, this, again);
    connect(window, &Window::fullScreenChanged, this, again);
    connect(window, &Window::maximizedChanged, this, again);
    // KWin remet le rayon de la décoration (aucun sans elle) : on le redonne
    connect(window, &Window::borderRadiusChanged, this, again);
    connect(window, &Window::closed, this, [this, window] {
        m_rounded.remove(window);
        updateOutline();
    });
    connect(window, &Window::minimizedChanged, this, &CornersEffect::updateOutline);
    connect(window, &Window::desktopsChanged, this, &CornersEffect::updateOutline);
    connect(window, &Window::frameGeometryChanged, this, [this, window] {
        if (window == m_active)
            updateOutline();
    });
    connect(window, &QObject::destroyed, this, [this, window] { m_rounded.remove(window); });
    update(window);
    updateOutline();
}

bool CornersEffect::wanted(const Window *window)
{
    if (window->isDeleted() || window->isDecorated() || window->isFullScreen()
        || window->maximizeMode() == MaximizeFull)
        return false;
    if (!window->isNormalWindow() && !window->isDialog())
        return false;
    if (window->isSpecialWindow() || window->isPopupWindow() || window->isInternal() || window->isLockScreen())
        return false;
    // Les fenêtres de Nashi dessinent déjà leurs coins (et leur ombre)
    const QString app = window->desktopFileName().toLower();
    const QString resource = window->resourceClass().toLower();
    return !app.startsWith(QLatin1String("org.nashi.")) && !resource.startsWith(QLatin1String("nashi"));
}

void CornersEffect::update(Window *window)
{
    if (wanted(window)) {
        const BorderRadius radius(Radius);
        if (window->borderRadius() != radius)
            window->setBorderRadius(radius);
        m_rounded.insert(window);
    } else if (m_rounded.remove(window) && !window->isDecorated()) {
        // Une décoration garde le rayon que KWin lui a donné
        window->setBorderRadius(BorderRadius());
    }
    if (window == m_active)
        updateOutline();
}

bool CornersEffect::eventFilter(QObject *watched, QEvent *event)
{
    // Clair ou sombre : KWin suit le schéma de couleurs de la session
    if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange)
        readAccent();
    return Effect::eventFilter(watched, event);
}

void CornersEffect::readAccent()
{
    const QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    const bool dark = QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
    QColor accent = NashiAccents::color(settings.value(QStringLiteral("appearance/palette")).toString(), dark);
    accent.setAlphaF(OutlineOpacity);
    if (m_accent == accent)
        return;
    m_accent = accent;
    updateOutline();
}

bool CornersEffect::shown(const Window *window)
{
    // Les surfaces du bureau (le bord du haut, les coins) sont « ordinaires »
    // pour KWin : seul leur type les distingue
    return !window->inherits("KWin::LayerShellV1Window")
        && !window->isDeleted() && !window->isMinimized() && window->isOnCurrentDesktop()
        && (window->isNormalWindow() || window->isDialog())
        && !window->isSpecialWindow() && !window->isPopupWindow() && !window->isInternal();
}

void CornersEffect::activated(EffectWindow *effectWindow)
{
    // La ligne, le bureau ou rien : on garde la dernière fenêtre
    Window *window = effectWindow ? effectWindow->window() : nullptr;
    if (window && shown(window))
        m_active = window;
    updateOutline();
}

void CornersEffect::updateOutline()
{
    Window *window = m_active;
    if (!window || !shown(window) || !window->windowItem() || window->isFullScreen()
        || window->maximizeMode() == MaximizeFull) {
        removeOutline();
        return;
    }

    // Seule, une fenêtre n'a pas à se distinguer ; ses dialogues ne comptent pas
    int count = 0;
    const auto windows = effects->stackingOrder();
    for (const EffectWindow *other : windows) {
        if (other->window() && shown(other->window()) && !other->window()->transientFor())
            ++count;
    }
    if (count < 2) {
        removeOutline();
        return;
    }

    const BorderRadius radius = window->borderRadius().isNull() ? BorderRadius(Radius) : window->borderRadius();
    const BorderOutline outline(OutlineWidth, m_accent, radius);
    const RectF rect(QPointF(0, 0), window->frameGeometry().size());
    if (m_outline && m_outlined == window) {
        m_outline->setInnerRect(rect);
        m_outline->setOutline(outline);
        return;
    }
    m_outline = std::make_unique<OutlinedBorderItem>(rect, outline, window->windowItem());
    m_outlined = window;
}

void CornersEffect::removeOutline()
{
    m_outline.reset();
    m_outlined.clear();
}
