#include "idlewatch.h"

#include <KIdleTime>

IdleWatch::IdleWatch(QObject *parent)
    : QObject(parent)
{
    auto *idleTime = KIdleTime::instance();
    m_timeout = idleTime->addIdleTimeout(Minutes * 60 * 1000);
    connect(idleTime, qOverload<int, int>(&KIdleTime::timeoutReached), this, [this, idleTime](int id) {
        if (id != m_timeout)
            return;
        setIdle(true);
        idleTime->catchNextResumeEvent();
    });
    connect(idleTime, &KIdleTime::resumingFromIdle, this, [this] { setIdle(false); });
}

IdleWatch::~IdleWatch()
{
    if (m_timeout >= 0)
        KIdleTime::instance()->removeIdleTimeout(m_timeout);
}

void IdleWatch::setIdle(bool idle)
{
    if (m_idle == idle)
        return;
    m_idle = idle;
    emit idleChanged();
}
