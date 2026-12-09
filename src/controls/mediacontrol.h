#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantMap>

class MediaControl : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap player READ player NOTIFY playerChanged)

public:
    explicit MediaControl(QObject *parent = nullptr);
    QVariantMap player() const { return m_player; }

    Q_INVOKABLE void playPause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    // Plein écran et sous-titres suivants, seulement pour Nashi Media (son
    // interface org.nashi.Media) ; sans effet pour les autres lecteurs
    Q_INVOKABLE void toggleCinema();
    Q_INVOKABLE void cycleSubtitles();
    void stop();

signals:
    void playerChanged();

private slots:
    void serviceChanged(const QString &name);
    void propertiesChanged(const QString &interface);

private:
    void refresh();
    void selectPlayer(const QMap<QString, QVariantMap> &players);
    void call(const QString &method, const QString &capability);
    void callNashi(const QString &method);

    QVariantMap m_player;
    QString m_service;
    QTimer m_refresh;
    quint64 m_generation = 0;
};
