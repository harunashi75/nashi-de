#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Applications ouvertes à la connexion : fichiers .desktop des dossiers
// « autostart » (XDG), lus avec les mêmes règles que la session Nashi.
// Une entrée du système se désactive par une copie personnelle marquée
// Hidden=true, comme le font Plasma et GNOME.
class AutostartSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // { id, name, comment, icon, command, enabled, removable } par nom
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    // Applications installées à proposer : { id, name, icon }
    Q_PROPERTY(QVariantList applications READ applications CONSTANT)

public:
    explicit AutostartSettings(QObject *parent = nullptr);

    QVariantList entries() const { return m_entries; }
    QVariantList applications() const;

    Q_INVOKABLE void reload();
    Q_INVOKABLE bool setEnabled(const QString &id, bool enabled);
    // id d'une application installée (nom de son fichier .desktop)
    Q_INVOKABLE bool addApplication(const QString &id);
    Q_INVOKABLE bool addScript(const QUrl &script);
    // Seulement les entrées ajoutées par l'utilisateur
    Q_INVOKABLE bool remove(const QString &id);

signals:
    void entriesChanged();
    void failed(const QString &message);

private:
    QString userDir() const;
    QString systemFile(const QString &id) const;
    bool fail(const QString &message);

    QVariantList m_entries;
    mutable QVariantList m_applications;
};
