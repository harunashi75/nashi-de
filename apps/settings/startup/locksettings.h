#pragma once

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Verrouillage de l'écran (KScreenLocker, dans KWin) : kscreenlockerrc,
// réglé sans le module kcm_screenlocker. Les changements s'appliquent
// tout de suite : KWin relit le fichier (org.kde.screensaver.configure).
class LockSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // timeout : minutes avant le verrouillage, 0 = jamais
    // lockOnResume : verrouiller à la mise en veille
    // grace : secondes sans mot de passe après le verrouillage,
    //         -1 = mot de passe jamais demandé
    // wallpaper : image de l'écran de verrouillage, "" = fond par défaut
    // otherWallpaper : autre type de fond, réglé dans KDE
    Q_PROPERTY(QVariantMap options READ options NOTIFY optionsChanged)

public:
    explicit LockSettings(QObject *parent = nullptr);

    QVariantMap options() const { return m_options; }

    Q_INVOKABLE void setTimeout(int minutes);
    Q_INVOKABLE void setLockOnResume(bool lock);
    Q_INVOKABLE void setGrace(int seconds);
    Q_INVOKABLE void setWallpaper(const QString &image);

    // Pour les tests : ne pas prévenir KWin
    void setNotifyKWin(bool notify) { m_notifyKWin = notify; }

signals:
    void optionsChanged();

private:
    void load();
    void save();

    QVariantMap m_options;
    bool m_notifyKWin = true;
};
