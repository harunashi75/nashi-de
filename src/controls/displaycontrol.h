#ifndef DISPLAYCONTROL_H
#define DISPLAYCONTROL_H

#include <QObject>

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

    int brightness() const;
    Q_INVOKABLE void setBrightness(int level);

    bool brightnessAvailable() const;

signals:
    void brightnessChanged();
    void brightnessAvailableChanged();

private:
    int m_brightness = 80;
    bool m_brightnessAvailable = false;

    void updateBrightnessAvailability();
};

#endif // DISPLAYCONTROL_H