#pragma once

#include <QDBusObjectPath>
#include <QImage>
#include <QObject>
#include <QStringList>
#include <QTemporaryDir>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Publie le lecteur sur D-Bus (MPRIS) : touches multimédia et panneau
// rapide du shell. Le QML décrit l'état et exécute les demandes.
// Bloque aussi la mise en veille de l'écran pendant une vidéo.
class Mpris : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // "Playing", "Paused" ou "Stopped"
    Q_PROPERTY(QString status MEMBER m_status NOTIFY statusChanged)
    Q_PROPERTY(QString title MEMBER m_title NOTIFY metadataChanged)
    Q_PROPERTY(QString artist MEMBER m_artist NOTIFY metadataChanged)
    Q_PROPERTY(QUrl url MEMBER m_url NOTIFY metadataChanged)
    // Pochette lue dans le fichier (QImage), et sa copie affichable
    Q_PROPERTY(QVariant cover READ cover WRITE setCover NOTIFY coverChanged)
    Q_PROPERTY(QUrl coverUrl READ coverUrl NOTIFY coverChanged)
    // En millisecondes, comme MediaPlayer
    Q_PROPERTY(qint64 duration MEMBER m_duration NOTIFY metadataChanged)
    Q_PROPERTY(qint64 position MEMBER m_position NOTIFY positionChanged)
    Q_PROPERTY(double volume MEMBER m_volume NOTIFY volumeChanged)
    Q_PROPERTY(bool hasMedia MEMBER m_hasMedia NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool canSkip MEMBER m_canSkip NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool keepAwake READ keepAwake WRITE setKeepAwake NOTIFY keepAwakeChanged)

public:
    explicit Mpris(QObject *parent = nullptr);

    bool keepAwake() const { return m_keepAwake; }
    void setKeepAwake(bool awake);

    QVariant cover() const { return m_cover; }
    void setCover(const QVariant &cover);
    QUrl coverUrl() const { return m_coverUrl; }

    // Après un saut demandé par l'utilisateur
    Q_INVOKABLE void seeked(qint64 position);

    QString status() const { return m_status; }
    QVariantMap metadata() const;
    qint64 position() const { return m_position; }
    double volume() const { return m_volume; }
    bool hasMedia() const { return m_hasMedia; }
    bool canSkip() const { return m_canSkip; }
    QString trackId() const;

signals:
    void statusChanged();
    void metadataChanged();
    void coverChanged();
    void positionChanged();
    void volumeChanged();
    void capabilitiesChanged();
    void keepAwakeChanged();
    void positionJumped(qlonglong microseconds);

    void playRequested();
    void pauseRequested();
    void playPauseRequested();
    void stopRequested();
    void nextRequested();
    void previousRequested();
    void seekRequested(qint64 position);
    void volumeRequested(double volume);
    void openRequested(const QUrl &url);
    void raiseRequested();
    void quitRequested();
    // Interface org.nashi.Media, pour la barre « Demande » du shell
    void fullscreenToggleRequested();
    void subtitlesCycleRequested();

private:
    void changed(const QStringList &names);

    QString m_status = QStringLiteral("Stopped");
    QString m_title;
    QString m_artist;
    QUrl m_url;
    QImage m_cover;
    QUrl m_coverUrl;
    QTemporaryDir m_coverDir;
    int m_coverCount = 0;
    qint64 m_duration = 0;
    qint64 m_position = 0;
    double m_volume = 1.0;
    bool m_hasMedia = false;
    bool m_canSkip = false;
    bool m_keepAwake = false;
    uint m_inhibitCookie = 0;
};
