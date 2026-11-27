#ifndef AUDIOCONTROL_H
#define AUDIOCONTROL_H

#include <QObject>
#include <QProcess>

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

    QProcess *m_audioMonitor = nullptr;

    void updateVolume();
    void updateMute();
    void refreshAudioState();
    void startAudioMonitor();
};

#endif // AUDIOCONTROL_H