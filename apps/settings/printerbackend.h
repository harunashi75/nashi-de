#pragma once

#include <QList>
#include <QString>

// Accès au service d'impression. Les appels sont bloquants : la page
// Imprimantes les lance hors du fil de l'interface. Chaque action renvoie
// un message d'erreur, ou une chaîne vide si elle a réussi.
class PrinterBackend
{
public:
    struct Printer
    {
        QString name;
        QString info;
        QString location;
        QString makeModel;
        QString uri;
        // 3 = disponible, 4 = impression en cours, 5 = arrêtée (IPP)
        int state = 3;
        QString stateMessage;
        bool accepting = true;
    };

    struct Job
    {
        int id = 0;
        QString printer;
        QString title;
        QString user;
        // Horodatage de création (secondes depuis 1970)
        qint64 created = 0;
        // 3 = en attente, 4 = retenue, 5 = en cours, 6 = arrêtée (IPP)
        int state = 3;
    };

    struct Device
    {
        QString uri;
        QString info;
        QString makeModel;
        // network, direct (USB…), file, serial
        QString deviceClass;
    };

    struct Snapshot
    {
        bool available = false;
        QList<Printer> printers;
        QList<Job> jobs;
        QString defaultPrinter;
    };

    virtual ~PrinterBackend() = default;

    virtual Snapshot read() = 0;
    // Imprimante par défaut de l'utilisateur (comme lpoptions -d)
    virtual QString setDefault(const QString &printer) = 0;
    virtual QString cancelJob(int id) = 0;
    virtual QString setPaused(const QString &printer, bool paused) = 0;
    virtual QString remove(const QString &printer) = 0;
    virtual QString printFile(const QString &printer, const QString &file, const QString &title) = 0;
    // Imprimantes branchées ou trouvées sur le réseau
    virtual QList<Device> discover(int timeoutSeconds) = 0;
    // File sans pilote (IPP Everywhere, AirPrint)
    virtual QString add(const QString &name, const QString &uri, const QString &info, const QString &location) = 0;
};

// Implémentation par libcups
class CupsBackend : public PrinterBackend
{
public:
    Snapshot read() override;
    QString setDefault(const QString &printer) override;
    QString cancelJob(int id) override;
    QString setPaused(const QString &printer, bool paused) override;
    QString remove(const QString &printer) override;
    QString printFile(const QString &printer, const QString &file, const QString &title) override;
    QList<Device> discover(int timeoutSeconds) override;
    QString add(const QString &name, const QString &uri, const QString &info, const QString &location) override;
};
