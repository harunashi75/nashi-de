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
    // Qui a agi : un identifiant, sinon le nom d'un programme (jamais
    // traduit). Écrit tel quel, traduit à l'affichage
    struct Who {
        static inline const QString Airi = QStringLiteral("@airi");
        static inline const QString Core = QStringLiteral("@core");
        static inline const QString Program = QStringLiteral("@program");   // sans nom
    };
    // Pourquoi
    struct Why {
        static inline const QString Asked = QStringLiteral("@asked");                 // tu l'avais demandé
        static inline const QString Harmless = QStringLiteral("@harmless");           // rien de sensible
        static inline const QString AllowedBefore = QStringLiteral("@allowed-before"); // autorisé pour toujours, avant
        static inline const QString AllowedAlways = QStringLiteral("@allowed-always"); // à l'instant, pour toujours
        static inline const QString AllowedOnce = QStringLiteral("@allowed-once");
        static inline const QString UnknownCaller = QStringLiteral("@unknown-caller");
        static inline const QString NotAllowed = QStringLiteral("@not-allowed");
    };

    // Une ligne. Le texte de « what » est celui du moment, dans la langue
    // « language » : montré tel quel dans cette langue ; dans une autre, la
    // demande (kind, value) est décrite dans la langue de l'écran. Les
    // fichiers d'avant (textes traduits, sans langue) se lisent tels quels.
    struct Entry {
        qint64 id = 0;
        QDateTime time;
        QString who;        // Who, ou le nom d'un programme
        QString what;       // ce qui a été fait, ou refusé, dans « language »
        QString why;        // Why
        QString kind;       // la demande faite
        QString value;      // et sa valeur
        QString subject;    // refusée : le programme qui la faisait
        QString language;   // « fr », « en »… ; vide : fichier d'avant
        QString undoKind;   // comment la défaire, vide si impossible
        QString undoValue;
        bool undone = false;
        bool refused = false;
    };

    explicit Journal(const QString &path, std::function<QDateTime()> now = {}, QObject *parent = nullptr);
    ~Journal() override;

    static QString defaultPath();
    // La langue des textes écrits maintenant (QLocale par défaut : celle de Nashi)
    static QString currentLanguage();
    // Ce que montre l'écran, dans la langue du moment
    static QString whoText(const Entry &entry);
    static QString whyText(const Entry &entry);
    static QString whatText(const Entry &entry);
    // Une demande en quelques mots (« Monter le volume », « Ouvrir
    // Firefox ») ; vide si on ne sait pas la dire sans son texte
    static QString describe(const QString &kind, const QString &value);
    // Les demandes que « describe » connaît
    static QStringList describedKinds();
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
    Q_INVOKABLE QString heading() const;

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
    // La période demandée en dernier (« hier »), pour le titre
    QString m_headingRequest;
    QTimer m_saveTimer;
};

}
