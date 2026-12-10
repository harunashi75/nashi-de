#pragma once

#include <QCoreApplication>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// Les rappels d'Airi, dans reminders.json. Airi les note, le bureau les
// affiche à l'heure dite : ils tiennent donc sans Airi et après un
// redémarrage.
class Reminders
{
    Q_DECLARE_TR_FUNCTIONS(Reminders)

public:
    struct Reminder {
        QDateTime when;
        QString text;
    };

    static constexpr int MaxReminders = 100;

    explicit Reminders(const QString &directory);

    // Du plus proche au plus lointain
    bool list(QList<Reminder> *reminders);
    bool add(const Reminder &reminder);
    bool removeAt(int index, Reminder *removed);
    // Retire ce rappel précis : une liste affichée a pu changer
    bool remove(const Reminder &reminder);
    // Retire et rend ceux dont l'heure est passée
    QList<Reminder> takeDue(const QDateTime &now);

    QString error() const { return m_error; }

    // « de sortir le pain dans 10 minutes » : le moment et la chose.
    // Sans moment compris, when est invalide
    static Reminder parse(const QString &request, const QDateTime &now);

private:
    bool read(QList<Reminder> *reminders);
    bool write(const QList<Reminder> &reminders);

    QString m_path;
    QString m_error;
};
