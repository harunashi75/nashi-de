#pragma once

#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantList>

// Les contrôles que les apps déclarent (kit/appcontrols.h, org.nashi.Controls) :
// le bureau les trouve sur D-Bus, en garde la dernière lecture et renvoie
// chaque geste à l'app qui l'a déclaré. Tant qu'un de ces contrôles est
// montré, il est relu chaque seconde (la position d'un film avance).
class AppControlsClient : public QObject
{
    Q_OBJECT

public:
    struct Entry {
        QString service;
        QString name;
        QString title;
        bool active = false;
        QVariantList parts;
        bool operator==(const Entry &other) const = default;
    };

    explicit AppControlsClient(QObject *parent = nullptr);

    // Ceux qui ont quelque chose à montrer ; l'app qu'on regarde d'abord
    const QList<Entry> &entries() const { return m_entries; }
    // Le contrôle d'un nom : l'entrée active, sinon la plus récente ; vide si aucune
    Entry entry(const QString &name) const;

    // Relit tout maintenant, puis chaque seconde un moment
    void refresh();
    void activate(const QString &service, const QString &kind, const QString &value);

    // La demande d'un geste, « appcontrol.<nom>.<instance>.<kind de l'app> » :
    // le nom du contrôle (sans point) le fait reconnaître par le bureau,
    // l'instance (le bout de nom de service après org.nashi.Controls.) dit
    // à quelle app le renvoyer
    static constexpr auto KindPrefix = "appcontrol.";
    static QString kind(const Entry &entry, const QString &local);
    // { service, kind de l'app } ; vide si ce n'est pas une telle demande
    static std::pair<QString, QString> split(const QString &kind);

signals:
    void changed();

private slots:
    void nameChanged(const QString &name);

private:
    void scan();
    void setEntries(QList<Entry> entries);

    QList<Entry> m_entries;
    QTimer m_scan;
    QTimer m_watching;
    quint64 m_generation = 0;
};
