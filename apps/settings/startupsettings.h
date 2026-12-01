#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class StartupSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE bool openAutostart();
    Q_INVOKABLE bool openLogin();
    Q_INVOKABLE bool openKeyboard();
    Q_INVOKABLE bool openMouse();
    Q_INVOKABLE bool openTouchpad();
    Q_INVOKABLE bool openUsers();
    Q_INVOKABLE bool copyLoginBackgroundPath();
};
