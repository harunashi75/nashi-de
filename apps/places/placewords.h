#pragma once

#include <QDateTime>
#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// Les mots de Lieux (design/calme/apps.html) : ce qu'est une chose (« une
// page », « une image », « du code »), quand elle a changé (« hier »,
// « 4 h »), combien un dossier en contient et ce qu'un volume a de libre.
class PlaceWords final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // « lieu », « archive », « page », « image », « film », « son »,
    // « code » ou « autre »
    Q_INVOKABLE static QString kind(const QString &name, bool directory);
    // Où une chose se pose dans l'étalage : « folders », « pictures » (images
    // et films), « documents » (ce qui se lit) ou « rest »
    static QString band(const QString &name, bool directory);
    // « une page », « une image »… ; pour « autre », le nom du type
    Q_INVOKABLE static QString kindWord(const QString &name, bool directory);
    // « à l'instant », « 20 min », « 4 h », « hier », « lundi », « octobre »,
    // « 2024 » : relatif à `now` (maintenant si invalide)
    Q_INVOKABLE static QString when(const QDateTime &time, const QDateTime &now = {});
    // Le moment où ranger une chose : « aujourd'hui », « hier », « cette
    // semaine », « ce mois-ci », « octobre », « 2024 »
    static QString moment(const QDateTime &time, const QDateTime &now);
    // Entrées visibles d'un dossier local ; -1 si on ne peut pas les compter
    Q_INVOKABLE static int count(const QUrl &folder);
    Q_INVOKABLE static QString things(int count);
    // Le début d'un fichier de texte local ; vide pour tout autre
    Q_INVOKABLE static QString excerpt(const QUrl &file);
    // « 14 Go libres » pour le volume qui contient `folder`
    Q_INVOKABLE static QString free(const QUrl &folder);
    Q_INVOKABLE static QString size(qint64 bytes);
    // Une archive que Lieux sait ouvrir (une image ISO n'en est pas une)
    Q_INVOKABLE static bool isArchive(const QString &name);
    // « base.zip », sinon « base 2.zip »… : un nom libre dans `folder`
    Q_INVOKABLE static QString freeName(const QUrl &folder, const QString &base, const QString &extension);
    // Une autre fenêtre de Lieux sur `folder` (« ouvre à côté »)
    Q_INVOKABLE static void openBeside(const QUrl &folder);
};
