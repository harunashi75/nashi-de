#include "homeinfo.h"

#include "eventstore.h"

#include <pwd.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

HomeInfo::HomeInfo(const QString &eventsPath, QObject *parent)
    : QObject(parent)
    , m_events(new EventStore(eventsPath, this))
{
    // L'agenda change dans une autre application ; « dans 12 min » avance
    m_timer.setInterval(60000);
    connect(&m_timer, &QTimer::timeout, this, [this] { refresh(QDateTime::currentDateTime()); });
    m_timer.start();
    refresh(QDateTime::currentDateTime());
}

QString HomeInfo::firstNameFrom(const QString &fullName, const QString &login)
{
    // Le champ GECOS sépare le nom du bureau et du téléphone par des virgules
    const QString first = fullName.section(u',', 0, 0).trimmed().section(u' ', 0, 0);
    const QString name = first.isEmpty() ? login : first;
    return name.left(1).toUpper() + name.mid(1);
}

QString HomeInfo::firstName() const
{
    const passwd *account = getpwuid(getuid());
    if (!account)
        return {};
    return firstNameFrom(QString::fromLocal8Bit(account->pw_gecos),
                         QString::fromLocal8Bit(account->pw_name));
}

void HomeInfo::refresh(const QDateTime &now)
{
    m_events->reload();

    QVariantMap next;
    for (int days = 0; days < 7 && next.isEmpty(); ++days) {
        const QDate date = now.date().addDays(days);
        const QVariantList events = m_events->eventsOn(date.toString(Qt::ISODate));
        for (const QVariant &value : events) {
            const QVariantMap event = value.toMap();
            const QString time = event.value(u"time"_s).toString();
            qint64 minutes = -1;
            if (!time.isEmpty()) {
                const QDateTime start(date, QTime::fromString(time, u"HH:mm"_s));
                if (start < now.addSecs(-59))
                    continue; // déjà passé
                minutes = (now.secsTo(start) + 59) / 60;
            }
            // Un événement à une heure précise passe avant « toute la journée »
            if (next.isEmpty() || (next.value(u"minutes"_s).toLongLong() < 0 && minutes >= 0)) {
                next = { { u"title"_s, event.value(u"title"_s) },
                         { u"date"_s, date.toString(Qt::ISODate) },
                         { u"time"_s, time },
                         { u"days"_s, days },
                         { u"minutes"_s, minutes } };
            }
        }
    }

    if (next != m_nextEvent) {
        m_nextEvent = next;
        emit nextEventChanged();
    }
}
