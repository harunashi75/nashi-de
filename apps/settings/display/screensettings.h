#pragma once

#include <kscreen/types.h>

#include <QDeadlineTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class ScreenSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY layoutChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY layoutChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY layoutChanged)
    Q_PROPERTY(bool available READ available NOTIFY layoutChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY transactionChanged)
    Q_PROPERTY(bool preview READ preview NOTIFY transactionChanged)
    Q_PROPERTY(int secondsLeft READ secondsLeft NOTIFY countdownChanged)

public:
    explicit ScreenSettings(QObject *parent = nullptr);
    ~ScreenSettings() override;

    QVariantList outputs() const { return m_outputs; }
    bool dirty() const { return m_outputs != m_liveOutputs; }
    bool ready() const { return m_ready; }
    bool available() const { return bool(m_live); }
    bool busy() const { return m_busy; }
    bool preview() const { return m_preview; }
    int secondsLeft() const { return m_secondsLeft; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setEnabled(int id, bool enabled);
    Q_INVOKABLE void setPrimary(int id);
    Q_INVOKABLE void setMode(int id, const QString &mode);
    Q_INVOKABLE void setScale(int id, double scale);
    Q_INVOKABLE void moveOutput(int id, double x, double y, int snapDistance = 0);
    Q_INVOKABLE void reset();
    Q_INVOKABLE void apply();
    Q_INVOKABLE void confirm();
    Q_INVOKABLE void revert();

signals:
    void layoutChanged();
    void transactionChanged();
    void countdownChanged();
    void failed(const QString &message);

private:
    bool editable() const { return m_draft && !m_busy && !m_preview; }
    KScreen::OutputPtr editableOutput(int id) const;
    void setLive(const KScreen::ConfigPtr &config);
    void loadBackend();
    void publishDraft();
    void updateCountdown();
    void finishRevert(const KScreen::ConfigPtr &config);

    KScreen::ConfigPtr m_live;
    KScreen::ConfigPtr m_draft;
    KScreen::ConfigPtr m_rollback;
    QVariantList m_outputs;
    QVariantList m_liveOutputs;
    QDeadlineTimer m_deadline;
    QTimer m_countdown;
    int m_secondsLeft = 0;
    bool m_ready = false;
    bool m_loading = false;
    bool m_busy = false;
    bool m_preview = false;
};
