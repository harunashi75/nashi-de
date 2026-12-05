#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Assistant au premier lancement (nashi-settings --welcome)
class WelcomeSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit WelcomeSettings(QObject *parent = nullptr);

    // Note l'assistant comme vu : il ne reviendra pas à la connexion
    Q_INVOKABLE void finish();

    // Ouvre Nashi Settings complet, dans un nouveau processus
    Q_INVOKABLE void openSettings();

    // Rouvre l'assistant (Réglages › À propos)
    Q_INVOKABLE void openWelcome();
};
