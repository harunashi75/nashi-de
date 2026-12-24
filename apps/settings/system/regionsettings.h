#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class RegionSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList locales READ locales NOTIFY localeChanged)
    Q_PROPERTY(QString language READ language NOTIFY localeChanged)
    Q_PROPERTY(QString region READ region NOTIFY localeChanged)
    Q_PROPERTY(bool localeAvailable READ localeAvailable NOTIFY localeChanged)
    // La langue de Nashi (kit/language.h), distincte de la langue système
    Q_PROPERTY(QString nashiLanguage READ nashiLanguage NOTIFY nashiLanguageChanged)
    Q_PROPERTY(QVariantList nashiLanguages READ nashiLanguages NOTIFY nashiLanguageChanged)
    Q_PROPERTY(QVariantList zones READ zones CONSTANT)
    Q_PROPERTY(QString timezone READ timezone NOTIFY clockChanged)
    Q_PROPERTY(bool clockAvailable READ clockAvailable NOTIFY clockChanged)
    Q_PROPERTY(bool canNtp READ canNtp NOTIFY clockChanged)
    Q_PROPERTY(bool ntp READ ntp NOTIFY clockChanged)
    Q_PROPERTY(bool synchronized READ synchronized NOTIFY clockChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit RegionSettings(QObject *parent = nullptr);

    QVariantList locales() const { return m_locales; }
    QString language() const;
    QString region() const;
    bool localeAvailable() const { return m_localeAvailable; }
    QString nashiLanguage() const;
    QVariantList nashiLanguages() const;
    QVariantList zones() const { return m_zones; }
    QString timezone() const;
    bool clockAvailable() const { return m_clockAvailable; }
    bool canNtp() const;
    bool ntp() const;
    bool synchronized() const;
    bool busy() const { return m_busy; }

    Q_INVOKABLE void setLanguage(const QString &value);
    Q_INVOKABLE void setRegion(const QString &value);
    Q_INVOKABLE void setNashiLanguage(const QString &code);
    Q_INVOKABLE void setTimezone(const QString &value);
    Q_INVOKABLE void setNtp(bool enabled);
    Q_INVOKABLE void setClock(const QString &date, const QString &time);
    Q_INVOKABLE QVariantMap clockText() const;

public slots:
    void refreshClock();

signals:
    void localeChanged();
    void nashiLanguageChanged();
    void clockChanged();
    void busyChanged();
    void failed(const QString &message);
    void clockSet();

private slots:
    void refreshLocale();

private:
    void finishWrite(const QString &service);
    void loadLocales(const QByteArray &data);
    void writeLocale(QVariantMap entries);
    void write(const QString &service, const QString &method, const QVariantList &args);

    QVariantList m_locales;
    QVariantList m_zones;
    QStringList m_localeIds;
    QStringList m_zoneIds;
    QVariantMap m_locale;
    QVariantMap m_clock;
    quint64 m_localeRead = 0;
    quint64 m_clockRead = 0;
    bool m_localeAvailable = false;
    bool m_clockAvailable = false;
    bool m_busy = false;
    bool m_pendingClockSet = false;
    QString m_waitingFor;
};
