#include "updatewatch.h"

#include <QSettings>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

UpdateWatch::UpdateWatch(Check check, std::function<bool()> online, QObject *parent)
    : QObject(parent)
    , m_check(std::move(check))
    , m_online(std::move(online))
{
    // Une session restée ouverte des jours, ou un réseau revenu : la question
    // se repose toutes les demi-heures, sans rien lancer si ce n'est pas l'heure
    m_timer.setTimerType(Qt::VeryCoarseTimer);
    m_timer.setInterval(30min);
    connect(&m_timer, &QTimer::timeout, this, &UpdateWatch::look);
    m_timer.start();
    QTimer::singleShot(3min, this, &UpdateWatch::look);
}

bool UpdateWatch::due(const QDateTime &checked, const QDateTime &now)
{
    return !checked.isValid() || checked > now || checked.addDays(1) <= now;
}

void UpdateWatch::look()
{
    if (m_checking || !m_online())
        return;
    if (!due(QSettings().value("updates/checked"_L1).toDateTime(), QDateTime::currentDateTimeUtc()))
        return;
    m_checking = true;
    m_check([this](bool ok) {
        m_checking = false;
        if (ok)
            QSettings().setValue("updates/checked"_L1, QDateTime::currentDateTimeUtc());
    });
}
