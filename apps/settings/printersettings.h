#pragma once

#include "printerbackend.h"

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <memory>

// Imprimantes, par le service CUPS (libcups) : liste, imprimante par
// défaut, file d'impression, et gestion sans kcm_printer_manager (ajout
// sans pilote, pause, page de test, suppression).
class PrinterSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // { id, label, location, makeModel, status, paused, isDefault }
    Q_PROPERTY(QVariantList printers READ printers NOTIFY changed)
    // { id, title, printer, owner, time, status }
    Q_PROPERTY(QVariantList jobs READ jobs NOTIFY changed)
    Q_PROPERTY(QString defaultPrinter READ defaultPrinter NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    // Appareils trouvés : { uri, label, makeModel, network, added, name }
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(bool discovering READ discovering NOTIFY devicesChanged)

public:
    explicit PrinterSettings(QObject *parent = nullptr);
    // Pour les tests : un autre service d'impression
    explicit PrinterSettings(std::shared_ptr<PrinterBackend> backend, QObject *parent = nullptr);

    QVariantList printers() const { return m_printers; }
    QVariantList jobs() const { return m_jobs; }
    QString defaultPrinter() const { return m_default; }
    bool available() const { return m_available; }
    bool ready() const { return m_ready; }
    bool busy() const { return m_busy; }
    QVariantList devices() const { return m_devices; }
    bool discovering() const { return m_discovering; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setDefault(const QString &name);
    Q_INVOKABLE void cancelJob(int id);
    Q_INVOKABLE void setPaused(const QString &name, bool paused);
    Q_INVOKABLE void remove(const QString &name);
    Q_INVOKABLE void printTestPage(const QString &name);
    Q_INVOKABLE void discover();
    // uri : adresse trouvée, ou saisie (« 192.168.1.20 » donne ipp://…/ipp/print)
    Q_INVOKABLE void add(const QString &name, const QString &uri, const QString &info, const QString &location);

    // Nom de file proposé, libre parmi les imprimantes existantes
    Q_INVOKABLE QString suggestName(const QString &text) const;
    // Message d'erreur, ou chaîne vide si le nom convient
    Q_INVOKABLE QString checkName(const QString &name) const;
    Q_INVOKABLE static QString normalizeUri(const QString &address);

signals:
    void changed();
    void devicesChanged();
    void failed(const QString &message);
    // Action réussie, avec un message à afficher (peut être vide)
    void done(const QString &action, const QString &message);

private:
    template<typename T>
    void inBackground(std::function<T()> work, std::function<void(T)> then);
    void action(const QString &name, std::function<QString()> work, const QString &message = {});
    void apply(const PrinterBackend::Snapshot &snapshot);

    std::shared_ptr<PrinterBackend> m_backend;
    QVariantList m_printers;
    QVariantList m_jobs;
    QVariantList m_devices;
    QString m_default;
    bool m_available = false;
    bool m_ready = false;
    bool m_busy = false;
    bool m_reading = false;
    bool m_discovering = false;
};
