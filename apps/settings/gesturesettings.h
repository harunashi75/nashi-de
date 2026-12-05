#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Gestes du pavé tactile ajoutés par le script KWin « nashi-gestures »
// (kwin/scripts/nashi-gestures). Écrit kwinrc : [Plugins] pour l'activer,
// [Script-nashi-gestures] pour l'action de chaque geste, relue par le
// script à chaque geste.
class GestureSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    // Gestes réglables : { id, label }
    Q_PROPERTY(QVariantList gestures READ gestures CONSTANT)
    // Actions possibles : { id, label }
    Q_PROPERTY(QVariantList choices READ choices CONSTANT)
    // Geste → action
    Q_PROPERTY(QVariantMap actions READ actions NOTIFY changed)

public:
    explicit GestureSettings(QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    QVariantList gestures() const;
    QVariantList choices() const;
    QVariantMap actions() const { return m_actions; }

    void setEnabled(bool enabled);
    Q_INVOKABLE void setAction(const QString &gesture, const QString &action);

    // Les tests n'écrivent que la configuration, sans parler à KWin
    void setApplyToKWin(bool apply) { m_applyToKWin = apply; }

signals:
    void changed();

private:
    void load();
    void reconfigure() const;

    bool m_enabled = true;
    QVariantMap m_actions;
    bool m_applyToKWin = true;
};
