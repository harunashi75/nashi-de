#pragma once

#include <effect/effect.h>

#include <QSet>

namespace KWin
{
class EffectWindow;
class Window;
}

// Les applications tierces sans barre de titre (Nashi Spatial la leur retire,
// ou elles n'en ont pas) ont des coins carrés, alors que celles de Nashi les
// arrondissent elles-mêmes. KWin sait découper une fenêtre selon un rayon
// (Window::setBorderRadius, ce qu'il fait pour les décorations) : l'effet le
// donne aux fenêtres ordinaires sans décoration, et le retire en plein écran
// ou agrandies. Les fenêtres décorées gardent le rayon de leur décoration.
class CornersEffect : public KWin::Effect
{
    Q_OBJECT

public:
    CornersEffect();
    ~CornersEffect() override;

    static bool supported();
    // Le même rayon que les fenêtres de Nashi (Theme.radiusLarge)
    static constexpr qreal Radius = 10;

private:
    void follow(KWin::EffectWindow *effectWindow);
    void update(KWin::Window *window);
    static bool wanted(const KWin::Window *window);

    // Celles qu'on a arrondies : on leur rend leurs coins en partant
    QSet<KWin::Window *> m_rounded;
};
