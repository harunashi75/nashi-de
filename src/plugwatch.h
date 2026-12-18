#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>

// Les clés et disques qu'on branche ou qu'on retire (d'après UDisks). Calme
// n'a plus d'avatar pour le dire : la ligne l'écrit (ui/Companion.qml).
//
// Le premier état lu est le point de départ : ce qui est déjà branché à
// l'ouverture de la session n'est pas une nouvelle.
class PlugWatch : public QObject
{
    Q_OBJECT

public:
    explicit PlugWatch(QObject *parent = nullptr);

    // Les disques comme UDisksClient::drives les donne
    void update(const QVariantList &drives);

    // Un support qu'on peut retirer, avec un média : pas le disque du système
    static bool isRemovable(const QVariantMap &drive);
    // Le nom d'une partition, sinon celui du disque
    static QString nameOf(const QVariantMap &drive);

signals:
    void plugged(const QString &name);
    void unplugged(const QString &name);

private:
    bool m_started = false;
    // chemin → nom
    QHash<QString, QString> m_known;
};
