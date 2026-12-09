#pragma once

#include <QObject>
#include <QString>
#include <QTime>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Veilleuse de KWin (lumière nocturne), au format de KWin 6.8 :
// - kwinrc [NightColor] : Active, NightTemperature et Mode (Constant,
//   ou DarkLight pour suivre la nuit) ;
// - knighttimerc : quand commence la nuit (Source=Location ou Times,
//   SunsetStart, SunriseStart), partagé avec Plasma.
// KWin relit ces fichiers dès la notification de KConfig. L'état en
// cours vient de org.kde.KWin.NightLight sur D-Bus.
class NightLightSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool available READ available NOTIFY stateChanged)
    // Couleurs chaudes appliquées en ce moment
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(int currentTemperature READ currentTemperature NOTIFY stateChanged)

    Q_PROPERTY(bool active READ active NOTIFY settingsChanged)
    // "Automatic" (coucher et lever du soleil), "Times" ou "Constant"
    Q_PROPERTY(QString mode READ mode NOTIFY settingsChanged)
    Q_PROPERTY(int temperature READ temperature NOTIFY settingsChanged)
    // « HH:MM »
    Q_PROPERTY(QString eveningBegin READ eveningBegin NOTIFY settingsChanged)
    Q_PROPERTY(QString morningBegin READ morningBegin NOTIFY settingsChanged)

public:
    explicit NightLightSettings(QObject *parent = nullptr);

    static constexpr int MinimumTemperature = 1000;
    static constexpr int MaximumTemperature = 6500;

    bool available() const { return m_available; }
    bool running() const { return m_running; }
    int currentTemperature() const { return m_currentTemperature; }
    bool active() const { return m_active; }
    QString mode() const { return m_mode; }
    int temperature() const { return m_temperature; }
    QString eveningBegin() const { return m_eveningBegin; }
    QString morningBegin() const { return m_morningBegin; }

    Q_INVOKABLE void setActive(bool active);
    // Relit les fichiers, qu'une autre application a pu modifier
    Q_INVOKABLE void refresh() { load(); }
    // Bouton de Pulse : tout de suite, en continu ; l'éteindre rend à la
    // veilleuse son horaire d'avant
    Q_INVOKABLE void setNow(bool on);
    Q_INVOKABLE void setMode(const QString &mode);
    Q_INVOKABLE void setTemperature(int kelvin);
    Q_INVOKABLE void setEveningBegin(const QString &time);
    Q_INVOKABLE void setMorningBegin(const QString &time);

    // Aperçu pendant que l'on fait glisser le curseur
    Q_INVOKABLE void preview(int kelvin);
    Q_INVOKABLE void stopPreview();

    // « 18:30 » -> QTime, invalide si le texte n'est pas une heure
    static QTime parseTime(const QString &time);

signals:
    void stateChanged();
    void settingsChanged();

private slots:
    void onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void load();
    void writeKWin(const char *key, const QString &value);
    void writeNightTime(const QString &group, const char *key, const QVariant &value);
    void applyState(const QVariantMap &properties);
    void fetchState();

    bool m_available = false;
    bool m_running = false;
    int m_currentTemperature = 6500;
    bool m_active = false;
    QString m_mode = QStringLiteral("Automatic");
    int m_temperature = 4500;
    QString m_eveningBegin = QStringLiteral("18:00");
    QString m_morningBegin = QStringLiteral("06:00");
};
