#pragma once

#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QVariantMap>

#include <functional>

class BluetoothAgent : public QDBusVirtualObject
{
    Q_OBJECT

public:
    explicit BluetoothAgent(QObject *parent);
    ~BluetoothAgent() override;

    void pair(const QString &device, std::function<void(bool, const QString &)> complete);
    bool busy() const { return !m_device.isEmpty(); }
    QVariantMap prompt() const { return m_prompt; }
    void answer(const QString &code);
    void cancel();

    QString introspect(const QString &path) const override;
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override;

signals:
    void promptChanged();

private:
    void registerAgent();
    void setPrompt(const QString &type = {}, const QString &code = {});
    void rejectRequest();
    void finish(const QString &error);

    QString m_device;
    QString m_owner;
    QVariantMap m_prompt;
    QDBusMessage m_request;
    std::function<void(bool, const QString &)> m_complete;
    bool m_cancelled = false;
    bool m_pairing = false;
};
