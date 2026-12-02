#pragma once

#include "controls/pactlprocess.h"

#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class AudioSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantMap output READ output NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap input READ input NOTIFY stateChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)
    Q_PROPERTY(bool available READ available NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit AudioSettings(QObject *parent = nullptr);

    QVariantMap output() const { return m_output; }
    QVariantMap input() const { return m_input; }
    bool ready() const { return m_ready; }
    bool available() const { return m_available; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void selectDevice(bool input, const QString &name);
    Q_INVOKABLE void selectPort(bool input, const QString &port);
    Q_INVOKABLE void setVolume(bool input, int volume);
    Q_INVOKABLE void setMuted(bool input, bool muted);

signals:
    void stateChanged();
    void busyChanged();
    void failed(const QString &message);

private:
    void scheduleRefresh();
    void refresh();
    void write(const QStringList &args);
    QString activeDevice(bool input) const;

    PactlMonitor m_monitor;
    QTimer m_refreshTimer;
    QVariantMap m_output;
    QVariantMap m_input;
    bool m_ready = false;
    bool m_available = false;
    bool m_busy = false;
    bool m_writing = false;
    bool m_reading = false;
    bool m_refreshPending = false;
    quint64 m_revision = 0;
};
