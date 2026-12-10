#include "reminderlist.h"

#include <QLocale>
#include <QVariantMap>

using namespace Qt::StringLiterals;

ReminderList::ReminderList(const QString &directory, QObject *parent)
    : QObject(parent)
    , m_reminders(directory)
{
    m_timer.setInterval(15000);
    connect(&m_timer, &QTimer::timeout, this, &ReminderList::check);
}

void ReminderList::start()
{
    m_timer.start();
    refresh();
}

void ReminderList::check()
{
    const auto reminders = m_reminders.takeDue(QDateTime::currentDateTime());
    for (const Reminders::Reminder &reminder : reminders)
        emit due(reminder.text);
    refresh();
}

void ReminderList::refresh()
{
    QList<Reminders::Reminder> reminders;
    m_reminders.list(&reminders);
    QVariantList upcoming;
    for (const Reminders::Reminder &reminder : std::as_const(reminders)) {
        upcoming.append(QVariantMap {
            { u"text"_s, reminder.text },
            { u"time"_s, QLocale().toString(reminder.when.toLocalTime(), u"ddd d MMM, HH:mm"_s) },
            { u"stamp"_s, reminder.when.toSecsSinceEpoch() },
        });
    }
    if (upcoming != m_upcoming) {
        m_upcoming = upcoming;
        emit changed();
    }
}

void ReminderList::cancel(const QString &text, qint64 stamp)
{
    m_reminders.remove({ QDateTime::fromSecsSinceEpoch(stamp), text });
    refresh();
}
