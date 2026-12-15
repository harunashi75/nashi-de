#pragma once

#include <QJsonObject>
#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Où l'on en était : la page d'un PDF, l'instant d'un film, le curseur d'un
// texte. Un petit fichier par application, lisible par son propriétaire
// seulement, pour les fichiers locaux.
class Positions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // Sous cette durée (une chanson, un extrait), on repart du début
    static constexpr qint64 MinimumDuration = 3 * 60 * 1000;
    // Les fichiers les plus anciens sont oubliés
    static constexpr int MaxFiles = 500;

    explicit Positions(QObject *parent = nullptr);
    Positions(const QString &path, QObject *parent);

    // Page à partir de 0 ; 0 : le début
    Q_INVOKABLE int page(const QUrl &file) const;
    Q_INVOKABLE void setPage(const QUrl &file, int page);
    // En millisecondes ; 0 : le début
    Q_INVOKABLE qint64 time(const QUrl &file) const;
    // Au tout début ou presque à la fin, le fichier est oublié
    Q_INVOKABLE void setTime(const QUrl &file, qint64 position, qint64 duration);
    // Un texte, par son chemin : { start, end, cursor, scroll } ; vide : le début
    Q_INVOKABLE QVariantMap caret(const QString &path) const;
    Q_INVOKABLE void setCaret(const QString &path, int start, int end, int cursor, int scroll);

private:
    QJsonObject read() const;
    // Rien à garder : le fichier est oublié
    void store(const QString &name, QJsonObject values);

    QString m_path;
};
