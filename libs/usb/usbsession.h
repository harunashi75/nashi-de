#pragma once

#include "imageio.h"
#include "udisksclient.h"

#include <QFutureWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <atomic>

// Écrire une image sur une clé USB, ou la formater
class UsbSession : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap image READ image NOTIFY imageChanged)
    Q_PROPERTY(bool hasImage READ hasImage NOTIFY imageChanged)
    Q_PROPERTY(QVariantList targets READ targets NOTIFY targetsChanged)
    // idle, preparing, writing, verifying, done, failed
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(double speed READ speed NOTIFY progressChanged)
    Q_PROPERTY(int remaining READ remaining NOTIFY progressChanged)
    Q_PROPERTY(QString message READ message NOTIFY stateChanged)
    Q_PROPERTY(QString targetPath READ targetPath NOTIFY stateChanged)

public:
    explicit UsbSession(UDisksClient *client, QObject *parent = nullptr);
    ~UsbSession() override;

    QVariantMap image() const { return m_image; }
    bool hasImage() const { return m_image.value(QStringLiteral("valid")).toBool(); }
    QVariantList targets() const { return m_targets; }
    QString state() const { return m_state; }
    bool running() const;
    double progress() const { return m_progress; }
    double speed() const { return m_speed; }
    int remaining() const { return m_remaining; }
    QString message() const { return m_message; }
    QString targetPath() const { return m_targetPath; }

    // Disques sur lesquels on peut écrire : amovibles, pas ceux du système
    static QVariantList removableTargets(const QVariantList &drives);

    Q_INVOKABLE void chooseImage(const QString &pathOrUrl);
    Q_INVOKABLE void clearImage();
    Q_INVOKABLE bool isTarget(const QString &drive) const;
    Q_INVOKABLE bool fits(const QString &drive) const;
    Q_INVOKABLE void write(const QString &drive, bool verify);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void eject();
    Q_INVOKABLE void format(const QString &drive, const QString &table, const QString &filesystem,
                            const QString &label);

signals:
    void imageChanged();
    void targetsChanged();
    void stateChanged();
    void progressChanged();

private:
    void setState(const QString &state, const QString &message = {});
    void updateTargets();
    void openDevice(const QString &block, const QString &mode, int flags,
                    const std::function<void(int fd)> &then);
    void startWriting(const QString &block);
    void startVerifying(const QString &block);
    void finishStep(const ImageIo::Result &result, bool wasWriting, const QString &block);
    void tick();

    UDisksClient *m_client;
    QVariantMap m_image;
    QVariantList m_targets;
    QString m_state = QStringLiteral("idle");
    QString m_message;
    QString m_targetPath;
    bool m_verify = true;
    bool m_formatting = false;

    std::atomic_bool m_cancel { false };
    std::atomic<qint64> m_done { 0 };
    qint64 m_total = 0;
    double m_progress = 0;
    double m_speed = 0;
    int m_remaining = -1;
    qint64 m_lastDone = 0;
    qint64 m_lastTime = 0;
    qint64 m_stepStart = 0;
    QTimer m_timer;
    QFutureWatcher<ImageIo::Result> m_watcher;
};
