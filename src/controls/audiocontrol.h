#ifndef AUDIOCONTROL_H
#define AUDIOCONTROL_H

#include <QObject>
#include "controls/pactlprocess.h"
#include <QTimer>

// Volume et sourdine de la sortie par défaut, via pactl (PulseAudio ou
// pipewire-pulse). Tous les appels sont asynchrones : l'interface ne
// se fige jamais en attendant pactl.
class AudioControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        int volume
        READ volume
        WRITE setVolume
        NOTIFY volumeChanged
    )

    Q_PROPERTY(
        bool muted
        READ muted
        WRITE setMuted
        NOTIFY mutedChanged
    )

public:
    explicit AudioControl(QObject *parent = nullptr);

    int volume() const;
    Q_INVOKABLE void setVolume(int level);

    bool muted() const;
    Q_INVOKABLE void setMuted(bool muted);
    Q_INVOKABLE void toggleMute();
    void toggleMicrophone();

signals:
    void volumeChanged();
    void mutedChanged();
    void microphoneToggled(bool muted);

private:
    int m_volume = 70;
    bool m_muted = false;
    bool m_microphoneBusy = false;

    // Curseur de volume : un seul pactl à la fois, la dernière
    // valeur demandée attend son tour (les intermédiaires sont
    // abandonnées).
    bool m_volumeBusy = false;
    int m_pendingVolume = -1;

    // Regroupe les rafales d'événements de « pactl subscribe »
    QTimer m_refreshTimer;

    PactlMonitor m_audioMonitor;

    void sendVolume();
    void scheduleRefresh();
    void refreshAudioState();
};

#endif // AUDIOCONTROL_H
