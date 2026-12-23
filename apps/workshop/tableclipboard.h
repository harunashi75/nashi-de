#pragma once

#include <QClipboard>
#include <QGuiApplication>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Le texte copié, pour coller un bloc de cases venu d'un autre tableau
class TableClipboard : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;
    Q_INVOKABLE static QString text() { return QGuiApplication::clipboard()->text(); }
};
