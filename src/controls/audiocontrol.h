#ifndef AUDIOCONTROL_H
#define AUDIOCONTROL_H

#include <QObject>
#include <QProcess>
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
    ~AudioControl() override;

    int volume() const;
    Q_INVOKABLE void setVolume(int level);

    bool muted() const;
    Q_INVOKABLE void setMuted(bool muted);
    Q_INVOKABLE void toggleMute();

signals:
    void volumeChanged();
    void mutedChanged();

private:
    int m_volume = 70;
    bool m_muted = false;

    // Curseur de volume : un seul pactl à la fois, la dernière
    // valeur demandée attend son tour (les intermédiaires sont
    // abandonnées).
    bool m_volumeBusy = false;
    int m_pendingVolume = -1;

    // Regroupe les rafales d'événements de « pactl subscribe »
    QTimer m_refreshTimer;

    QProcess *m_audioMonitor = nullptr;

    void sendVolume();
    void scheduleRefresh();
    void refreshAudioState();
    void startAudioMonitor();
};

#endif // AUDIOCONTROL_H
