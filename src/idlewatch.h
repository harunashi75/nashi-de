#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Personne n'a touché l'ordinateur depuis un moment (KIdleTime). Nashi Aura
// laisse alors revenir la vie ambiante, même derrière les fenêtres.
class IdleWatch : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool idle READ idle NOTIFY idleChanged)

public:
    explicit IdleWatch(QObject *parent = nullptr);
    ~IdleWatch() override;

    bool idle() const { return m_idle; }

    // Dix minutes sans clavier ni souris
    static constexpr int Minutes = 10;

signals:
    void idleChanged();

private:
    void setIdle(bool idle);

    bool m_idle = false;
    int m_timeout = -1;
};
