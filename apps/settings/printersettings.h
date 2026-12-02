#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class PrinterSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList printers READ printers NOTIFY changed)
    Q_PROPERTY(QVariantList jobs READ jobs NOTIFY changed)
    Q_PROPERTY(QString defaultPrinter READ defaultPrinter NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    explicit PrinterSettings(QObject *parent = nullptr) : QObject(parent) {}

    QVariantList printers() const { return m_printers; }
    QVariantList jobs() const { return m_jobs; }
    QString defaultPrinter() const { return m_default; }
    bool available() const { return m_available; }
    bool ready() const { return m_ready; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setDefault(const QString &name);
    Q_INVOKABLE void cancelJob(const QString &id);
    Q_INVOKABLE void openManager();

signals:
    void changed();
    void failed(const QString &message);

private:
    void command(const QString &program, const QStringList &args, const QString &error);

    QVariantList m_printers;
    QVariantList m_jobs;
    QString m_default;
    bool m_available = false;
    bool m_ready = false;
    bool m_busy = false;
    bool m_reading = false;
    quint64 m_revision = 0;
};
