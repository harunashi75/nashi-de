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

    // Sorties audio : { name, description, kind, active }
    Q_PROPERTY(
        QVariantList outputs
        READ outputs
        NOTIFY outputsChanged
    )

public:
    explicit AudioControl(QObject *parent = nullptr);

    int volume() const;
    Q_INVOKABLE void setVolume(int level);

    bool muted() const;
    Q_INVOKABLE void setMuted(bool muted);
    Q_INVOKABLE void toggleMute();
    void toggleMicrophone();
    // Le micro par défaut : 1 ouvert, 0 coupé, -1 inconnu (pas de micro)
    int microphone() const { return m_microphone; }
    void setMicrophoneMuted(bool muted);

    QVariantList outputs() const;

    // Sortie par défaut ; les flux déjà en cours la suivent
    Q_INVOKABLE void setOutput(const QString &name);

signals:
    void volumeChanged();
    void mutedChanged();
    void outputsChanged();
    void microphoneToggled(bool muted);
    void microphoneChanged();

private:
    int m_volume = 70;
    bool m_muted = false;
    bool m_microphoneBusy = false;
    int m_microphone = -1;
    void refreshMicrophone();
    void storeMicrophone(bool muted);

    // Curseur de volume : un seul pactl à la fois, la dernière
    // valeur demandée attend son tour (les intermédiaires sont
    // abandonnées).
    bool m_volumeBusy = false;
    int m_pendingVolume = -1;

    // Regroupe les rafales d'événements de « pactl subscribe »
    QTimer m_refreshTimer;

    PactlMonitor m_audioMonitor;

    QVariantList m_outputs;
    bool m_outputsBusy = false;

    void refreshOutputs();
    void sendVolume();
    void scheduleRefresh();
    void refreshAudioState();
};

#endif // AUDIOCONTROL_H
