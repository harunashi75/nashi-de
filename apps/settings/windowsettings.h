#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Fenêtres : sélecteur Alt+Tab, mosaïque par les bords de l'écran et
// effets de KWin. Écrit kwinrc puis demande à KWin de relire sa
// configuration (et charge ou retire l'effet tout de suite).
class WindowSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Sélecteurs installés : { id, label }, celui de Nashi en premier
    Q_PROPERTY(QVariantList switchers READ switchers CONSTANT)
    // switcher, allDesktops, onePerApp, edgeMaximize, edgeTiling,
    // hotCorner, wobbly, magiclamp, blur, shakecursor
    Q_PROPERTY(QVariantMap options READ options NOTIFY optionsChanged)

public:
    explicit WindowSettings(QObject *parent = nullptr);

    QVariantList switchers() const { return m_switchers; }
    QVariantMap options() const { return m_options; }

    Q_INVOKABLE void setOption(const QString &key, const QVariant &value);

    // Les tests n'écrivent que la configuration, sans parler à KWin
    void setApplyToKWin(bool apply) { m_applyToKWin = apply; }

signals:
    void optionsChanged();

private:
    void load();
    void findSwitchers();
    void reconfigure() const;
    void toggleEffect(const QString &effect, bool enabled) const;

    QVariantList m_switchers;
    QVariantMap m_options;
    bool m_applyToKWin = true;
};
