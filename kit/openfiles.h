#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Depuis le QML d'une app : « voici ce que je montre » (voir openstate.h)
class OpenFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit OpenFiles(QObject *parent = nullptr);

    // Chemins ou adresses, dans l'ordre à rouvrir
    Q_INVOKABLE void set(const QVariantList &items);

    // Un fichier local devient un chemin ; un mot de passe dans une adresse
    // n'est jamais gardé
    static QStringList arguments(const QVariantList &items);
};
