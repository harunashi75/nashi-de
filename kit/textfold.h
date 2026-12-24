#pragma once

#include "foldtext.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Nashi::foldText pour l'interface : chercher sans se soucier des accents ni
// des majuscules, avec les mêmes règles que le C++.
class TextFold : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE static QString fold(const QString &text) { return Nashi::foldText(text); }
};
