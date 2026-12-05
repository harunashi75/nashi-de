#pragma once

#include <kscreen/types.h>

#include <QObject>
#include <QScreen>
#include <QString>

// Écrans vus par le shell : l'écran principal choisi dans Réglages ›
// Affichage (priorité KScreen, que Qt ne connaît pas sous Wayland) et
// l'écran actif de KWin, où s'ouvrent les panneaux appelés au clavier.
class ScreenOrder : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString primaryName READ primaryName NOTIFY primaryChanged)

public:
    explicit ScreenOrder(QObject *parent = nullptr);

    // Lit la configuration une première fois, en attendant la réponse :
    // le shell se place d'emblée sur le bon écran. Puis suit les
    // changements.
    void load();

    QString primaryName() const { return m_primary; }

    // Nom de l'écran actif selon KWin (souris, fenêtre active). Vide si
    // KWin ne répond pas.
    Q_INVOKABLE QString activeName() const;

    // Écran Qt de ce nom, pour LayerShell.Window.screen (les écrans de
    // Qt.application.screens ne sont pas des QScreen). Null si absent.
    Q_INVOKABLE QScreen *screen(const QString &name) const;

signals:
    void primaryChanged();

private:
    void update();

    KScreen::ConfigPtr m_config;
    QString m_primary;
};
