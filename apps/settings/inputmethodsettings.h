#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Méthode de saisie lancée par KWin (fcitx5, clavier à l'écran…), réglée
// sans le module « Clavier virtuel » de KDE : kwinrc, [Wayland] InputMethod.
class InputMethodSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // { id : chemin du fichier .desktop, vide pour aucune ; label }
    Q_PROPERTY(QVariantList methods READ methods CONSTANT)
    Q_PROPERTY(QString current READ current NOTIFY currentChanged)

public:
    explicit InputMethodSettings(QObject *parent = nullptr);

    QVariantList methods() const { return m_methods; }
    QString current() const { return m_current; }

    Q_INVOKABLE void setCurrent(const QString &path);

signals:
    void currentChanged();

private:
    QVariantList m_methods;
    QString m_current;
};
