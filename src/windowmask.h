#pragma once

#include <QObject>
#include <QRect>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

// Zone d'une fenêtre qui reçoit le pointeur (région d'entrée Wayland) :
// le reste, transparent, laisse passer les clics. Permet de garder une
// surface de taille fixe au lieu de la redimensionner.
class WindowMask : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // Un rectangle vide rend toute la fenêtre cliquable (règle de Qt)
    Q_INVOKABLE void setInputRect(QWindow *window, const QRect &rect)
    {
        if (!window)
            return;

        window->setMask(QRegion(rect));
        // La région n'est appliquée qu'avec l'image suivante
        window->requestUpdate();
    }
};
