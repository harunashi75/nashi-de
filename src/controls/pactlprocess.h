#pragma once

#include <QObject>
#include <QProcess>

#include <functional>

namespace Pactl
{
void run(QObject *context, const QStringList &args,
         std::function<void(bool, const QByteArray &)> done);
}

class PactlMonitor : public QObject
{
    Q_OBJECT

public:
    explicit PactlMonitor(QObject *parent = nullptr);
    ~PactlMonitor() override;

signals:
    void eventReceived(const QByteArray &line);
    void connected();

private:
    QProcess m_process;
    QByteArray m_buffer;
};
