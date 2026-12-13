#pragma once

#include "nashicore.h"

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <functional>

namespace Core {

// Le journal de confiance : tout ce que Nashi a fait pour toi, qui l'a fait
// et pourquoi, chaque ligne défaisable quand elle peut l'être. Airi et la
// ligne (« tu l'avais demandé »), un autre programme (« tu l'as autorisé »),
// et ce que Core a refusé. Ce que tu règles toi-même dans un contrôle n'y
// est pas : ce n'est pas fait pour toi.
//
// « qu'as-tu fait ? », « qu'as-tu fait hier ? » l'ouvrent. Il reste sur
// l'ordinateur (~/.local/share/nashi/journal.json, lisible par toi seul) et
// oublie ce qui a plus de 30 jours.
class Journal : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    struct Entry {
        qint64 id = 0;
        QDateTime time;
        QString who;        // « Airi », « Core », le nom d'un programme
        QString what;       // ce qui a été fait, ou refusé
        QString why;        // « tu l'avais demandé », « tu l'as autorisé »…
        QString kind;       // la demande faite
        QString undoKind;   // comment la défaire, vide si impossible
        QString undoValue;
        bool undone = false;
        bool refused = false;
    };

    explicit Journal(const QString &path, std::function<QDateTime()> now = {}, QObject *parent = nullptr);
    ~Journal() override;

    static QString defaultPath();
    static constexpr int KeepDays = 30;

    int revision() const { return m_revision; }
    const QList<Entry> &entries() const { return m_entries; }
    const Entry *entry(qint64 id) const;

    qint64 record(Entry entry);
    void setWhat(qint64 id, const QString &what);
    void markUndone(qint64 id);

    // Pour l'écran du journal : [{ id, time, who, what, why, undoable,
    // undone, refused }], du plus ancien au plus récent. Sans dates :
    // aujourd'hui
    Q_INVOKABLE QVariantList between(const QDateTime &from = {}, const QDateTime &to = {}) const;
    // « aujourd'hui », « hier », « mardi » : le titre de l'écran
    Q_INVOKABLE QString heading() const { return m_heading; }

    // « qu'as-tu fait ? » : journal.show, avec une période facultative
    void registerIn(NashiCore &core);

signals:
    void changed();
    // L'écran du journal doit s'ouvrir sur cette période
    void shown(const QDateTime &from, const QDateTime &to);

private:
    QDateTime now() const { return m_now ? m_now() : QDateTime::currentDateTime(); }
    bool span(const QString &text, QDateTime *from, QDateTime *to, QString *label) const;
    void load();
    void saveSoon();
    void save();
    void touch();

    QString m_path;
    std::function<QDateTime()> m_now;
    QList<Entry> m_entries;
    qint64 m_next = 1;
    int m_revision = 0;
    QString m_heading;
    QTimer m_saveTimer;
};

}
