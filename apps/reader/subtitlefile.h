#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// Sous-titres externes (SRT, WebVTT, ASS/SSA, MicroDVD) et paroles (LRC),
// lus dans un fichier à côté de la vidéo ou choisi par l'utilisateur
class SubtitleFile : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl source READ source NOTIFY changed)
    Q_PROPERTY(bool loaded READ loaded NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    struct Cue
    {
        qint64 start;
        qint64 end;
        QString text;
    };

    using QObject::QObject;

    QUrl source() const { return m_source; }
    bool loaded() const { return !m_cues.isEmpty(); }
    int count() const { return m_cues.size(); }

    // Faux si le fichier est illisible ou ne contient aucun sous-titre
    Q_INVOKABLE bool load(const QUrl &file);
    Q_INVOKABLE void clear();
    // Texte (balises b, i, u seulement) à afficher à cet instant
    Q_INVOKABLE QString textAt(qint64 milliseconds) const;

    // Analyse d'un contenu déjà décodé ; utilisé aussi par les tests
    static QList<Cue> parse(const QString &content, const QString &suffix, double framesPerSecond = 25);
    static QString decode(const QByteArray &data);

signals:
    void changed();

private:
    QUrl m_source;
    QList<Cue> m_cues;
};
