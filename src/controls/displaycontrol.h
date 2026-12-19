#ifndef DISPLAYCONTROL_H
#define DISPLAYCONTROL_H

#include <QObject>
#include <QString>

// Luminosité de l'écran. Lecture dans /sys/class/backlight, écriture
// par logind (Session.SetBrightness sur D-Bus) : pas de droits root,
// pas d'outil externe, aucun appel bloquant.
class DisplayControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        int brightness
        READ brightness
        WRITE setBrightness
        NOTIFY brightnessChanged
    )

    Q_PROPERTY(
        bool brightnessAvailable
        READ brightnessAvailable
        NOTIFY brightnessAvailableChanged
    )

public:
    explicit DisplayControl(QObject *parent = nullptr);
    void watchBrightnessKeys();

    int brightness() const;
    Q_INVOKABLE void setBrightness(int level);
    // Touches de luminosité sans PowerDevil : monte ou baisse de `step` %
    // et montre l'indicateur
    void stepBrightness(int step);

    bool brightnessAvailable() const;

signals:
    void brightnessChanged();
    void brightnessAvailableChanged();
    void brightnessIndicator(int level);

private slots:
    void onPowerDevilBrightness(const QString &display, int value);

private:
    int m_brightness = 80;
    bool m_brightnessAvailable = false;

    // Rétroéclairage choisi (ex. « intel_backlight ») et sa valeur max
    QString m_device;
    int m_maxBrightness = 0;
    quint64 m_indicatorGeneration = 0;

    // Curseur : un seul appel logind à la fois, la dernière valeur
    // demandée attend son tour.
    bool m_busy = false;
    int m_pendingLevel = -1;

    void detectBacklight();
    void sendBrightness();
};

#endif // DISPLAYCONTROL_H
