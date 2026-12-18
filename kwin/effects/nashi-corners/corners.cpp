#include "corners.h"

#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <scene/borderradius.h>
#include <window.h>

using namespace KWin;

CornersEffect::CornersEffect()
{
    connect(effects, &EffectsHandler::windowAdded, this, &CornersEffect::follow);
    const auto windows = effects->stackingOrder();
    for (EffectWindow *window : windows)
        follow(window);
}

CornersEffect::~CornersEffect()
{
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
    connect(window, &Window::closed, this, [this, window] { m_rounded.remove(window); });
    connect(window, &QObject::destroyed, this, [this, window] { m_rounded.remove(window); });
    update(window);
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
        return;
    }
    // Une décoration garde le rayon que KWin lui a donné
    if (m_rounded.remove(window) && !window->isDecorated())
        window->setBorderRadius(BorderRadius());
}
