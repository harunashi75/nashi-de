#pragma once

#include <QObject>
#include <QVariantList>

// Réglages › Web : le moteur de recherche de la ligne, gardé par WebLogic dans
// ~/.config/Nashi/NashiWeb.conf
class WebSettings : public QObject
{
    Q_OBJECT
    // { id, label }
    Q_PROPERTY(QVariantList engines READ engines CONSTANT)
    Q_PROPERTY(QString searchEngine READ searchEngine NOTIFY changed)

public:
    explicit WebSettings(QObject *parent = nullptr);

    QVariantList engines() const;
    QString searchEngine() const;

    Q_INVOKABLE void setSearchEngine(const QString &id);

signals:
    void changed();
};
