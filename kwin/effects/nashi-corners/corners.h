#pragma once

#include <effect/effect.h>

#include <scene/outlinedborderitem.h>

#include <QColor>
#include <QFileSystemWatcher>
#include <QPointer>
#include <QSet>

#include <memory>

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
//
// Il dessine aussi le contour de la fenêtre active, à l'accent, dès que
// plusieurs fenêtres sont visibles : ici, toutes l'ont pareil, celles de
// Nashi comme les autres. Quand le clavier va à la ligne, le contour reste
// sur la fenêtre qui le retrouvera.
class CornersEffect : public KWin::Effect
{
    Q_OBJECT

public:
    CornersEffect();
    ~CornersEffect() override;

    static bool supported();
    // Le même rayon que les fenêtres de Nashi (Theme.radiusLarge)
    static constexpr qreal Radius = 10;
    static constexpr qreal OutlineWidth = 2;
    // Léger : l'accent, un peu fondu dans ce qui est derrière
    static constexpr qreal OutlineOpacity = 0.75;

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void follow(KWin::EffectWindow *effectWindow);
    void update(KWin::Window *window);
    static bool wanted(const KWin::Window *window);

    void activated(KWin::EffectWindow *effectWindow);
    void readAccent();
    void updateOutline();
    void removeOutline();
    // Une fenêtre ordinaire, qu'on voit dans l'espace courant
    static bool shown(const KWin::Window *window);

    // Celles qu'on a arrondies : on leur rend leurs coins en partant
    QSet<KWin::Window *> m_rounded;

    // La dernière fenêtre ordinaire active, et son contour
    QPointer<KWin::Window> m_active;
    QPointer<KWin::Window> m_outlined;
    std::unique_ptr<KWin::OutlinedBorderItem> m_outline;
    QColor m_accent;
    QFileSystemWatcher m_settings;
};
