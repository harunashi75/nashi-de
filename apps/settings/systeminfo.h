#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Informations affichées dans « À propos » (lues une fois au démarrage)
class SystemInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString nashiVersion READ nashiVersion CONSTANT)
    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString kernel READ kernel CONSTANT)
    Q_PROPERTY(QString hostName READ hostName CONSTANT)
    Q_PROPERTY(QString userName READ userName CONSTANT)
    Q_PROPERTY(QString cpuModel READ cpuModel CONSTANT)
    Q_PROPERTY(QString memory READ memory CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)

public:
    explicit SystemInfo(QObject *parent = nullptr);

    QString nashiVersion() const;
    QString osName() const;
    QString kernel() const;
    QString hostName() const;
    QString userName() const;
    QString cpuModel() const;
    QString memory() const;
    QString qtVersion() const;

private:
    QString m_cpuModel;
    QString m_memory;
};
