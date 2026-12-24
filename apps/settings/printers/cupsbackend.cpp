#include "printerbackend.h"

#include <cups/adminutil.h>
#include <cups/cups.h>

#include <QByteArray>
#include <QCoreApplication>

using namespace Qt::StringLiterals;

// libcups garde ses réglages par fil d'exécution : chaque appel prépare le
// sien. Pas de mot de passe demandé dans un terminal invisible : les
// membres du groupe d'administration de CUPS (wheel, sys) sont reconnus
// par la connexion locale.

namespace
{
const char *noPassword(const char *, http_t *, const char *, const char *, void *)
{
    return nullptr;
}

void prepareThread()
{
    cupsSetPasswordCB2(noPassword, nullptr);
}

QString lastError()
{
    const ipp_status_t status = cupsLastError();
    if (status <= IPP_STATUS_OK_EVENTS_COMPLETE)
        return {};
    if (status == IPP_STATUS_ERROR_NOT_AUTHORIZED || status == IPP_STATUS_ERROR_FORBIDDEN
        || status == IPP_STATUS_ERROR_NOT_AUTHENTICATED || status == IPP_STATUS_ERROR_CUPS_AUTHENTICATION_CANCELED)
        return QCoreApplication::translate("CupsBackend", "Autorisation refusée : votre compte doit faire partie du groupe d’administration de CUPS (wheel ou sys).");
    if (status == IPP_STATUS_ERROR_SERVICE_UNAVAILABLE)
        return QCoreApplication::translate("CupsBackend", "Le service d’impression CUPS ne répond pas.");
    const QString detail = QString::fromUtf8(cupsLastErrorString());
    return detail.isEmpty() ? QCoreApplication::translate("CupsBackend", "Erreur du service d’impression.") : detail;
}

QByteArray printerUri(const QString &printer)
{
    char uri[HTTP_MAX_URI];
    httpAssembleURIf(HTTP_URI_CODING_ALL, uri, sizeof uri, "ipp", nullptr, "localhost", ippPort(),
                     "/printers/%s", printer.toUtf8().constData());
    return QByteArray(uri);
}

ipp_t *adminRequest(ipp_op_t operation, const QString &printer)
{
    ipp_t *request = ippNewRequest(operation);
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_URI, "printer-uri", nullptr, printerUri(printer).constData());
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAME, "requesting-user-name", nullptr, cupsUser());
    return request;
}

QString send(ipp_t *request, const char *resource = "/admin/")
{
    ippDelete(cupsDoRequest(CUPS_HTTP_DEFAULT, request, resource));
    return lastError();
}

QString text(ipp_attribute_t *attribute)
{
    return attribute ? QString::fromUtf8(ippGetString(attribute, 0, nullptr)) : QString();
}
}

PrinterBackend::Snapshot CupsBackend::read()
{
    prepareThread();
    Snapshot snapshot;

    ipp_t *request = ippNewRequest(IPP_OP_CUPS_GET_PRINTERS);
    static const char *const wanted[] = {
        "printer-name", "printer-info", "printer-location", "printer-make-and-model", "device-uri",
        "printer-state", "printer-state-message", "printer-is-accepting-jobs", "printer-type",
    };
    ippAddStrings(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "requested-attributes",
                  int(std::size(wanted)), nullptr, wanted);
    ipp_t *response = cupsDoRequest(CUPS_HTTP_DEFAULT, request, "/");
    if (!response) {
        // Service absent ou arrêté
        return snapshot;
    }
    snapshot.available = true;

    Printer printer;
    bool inPrinter = false;
    const auto flush = [&] {
        if (inPrinter && !printer.name.isEmpty())
            snapshot.printers.append(printer);
        printer = Printer();
        inPrinter = false;
    };
    for (ipp_attribute_t *attr = ippFirstAttribute(response); attr; attr = ippNextAttribute(response)) {
        const char *name = ippGetName(attr);
        if (!name) {
            flush();
            continue;
        }
        if (ippGetGroupTag(attr) != IPP_TAG_PRINTER)
            continue;
        inPrinter = true;
        const QByteArray key(name);
        if (key == "printer-name")
            printer.name = text(attr);
        else if (key == "printer-info")
            printer.info = text(attr);
        else if (key == "printer-location")
            printer.location = text(attr);
        else if (key == "printer-make-and-model")
            printer.makeModel = text(attr);
        else if (key == "device-uri")
            printer.uri = text(attr);
        else if (key == "printer-state")
            printer.state = ippGetInteger(attr, 0);
        else if (key == "printer-state-message")
            printer.stateMessage = text(attr);
        else if (key == "printer-is-accepting-jobs")
            printer.accepting = ippGetBoolean(attr, 0);
    }
    flush();
    ippDelete(response);

    // Défaut : celui de l'utilisateur (~/.cups/lpoptions), sinon du système
    cups_dest_t *dests = nullptr;
    const int count = cupsGetDests2(CUPS_HTTP_DEFAULT, &dests);
    if (cups_dest_t *dest = cupsGetDest(nullptr, nullptr, count, dests))
        snapshot.defaultPrinter = QString::fromUtf8(dest->name);
    cupsFreeDests(count, dests);

    cups_job_t *jobs = nullptr;
    const int jobCount = cupsGetJobs2(CUPS_HTTP_DEFAULT, &jobs, nullptr, 0, CUPS_WHICHJOBS_ACTIVE);
    for (int i = 0; i < jobCount; ++i) {
        snapshot.jobs.append(Job {
            jobs[i].id,
            QString::fromUtf8(jobs[i].dest),
            QString::fromUtf8(jobs[i].title),
            QString::fromUtf8(jobs[i].user),
            qint64(jobs[i].creation_time),
            int(jobs[i].state),
        });
    }
    cupsFreeJobs(jobCount, jobs);
    return snapshot;
}

QString CupsBackend::setDefault(const QString &printer)
{
    prepareThread();
    cups_dest_t *dests = nullptr;
    const int count = cupsGetDests2(CUPS_HTTP_DEFAULT, &dests);
    bool found = false;
    for (int i = 0; i < count; ++i) {
        const bool chosen = !dests[i].instance && printer == QString::fromUtf8(dests[i].name);
        dests[i].is_default = chosen;
        found = found || chosen;
    }
    // Écrit ~/.cups/lpoptions, comme lpoptions -d
    const int written = found ? cupsSetDests2(CUPS_HTTP_DEFAULT, count, dests) : -1;
    cupsFreeDests(count, dests);
    if (!found)
        return QCoreApplication::translate("CupsBackend", "Imprimante introuvable.");
    return written == 0 ? QString() : QCoreApplication::translate("CupsBackend", "Impossible d’enregistrer l’imprimante par défaut.");
}

QString CupsBackend::cancelJob(int id)
{
    prepareThread();
    cupsCancelJob2(CUPS_HTTP_DEFAULT, nullptr, id, 0);
    return lastError();
}

QString CupsBackend::setPaused(const QString &printer, bool paused)
{
    prepareThread();
    if (paused)
        return send(adminRequest(IPP_OP_PAUSE_PRINTER, printer));
    const QString error = send(adminRequest(IPP_OP_RESUME_PRINTER, printer));
    if (!error.isEmpty())
        return error;
    return send(adminRequest(IPP_OP_CUPS_ACCEPT_JOBS, printer));
}

QString CupsBackend::remove(const QString &printer)
{
    prepareThread();
    return send(adminRequest(IPP_OP_CUPS_DELETE_PRINTER, printer));
}

QString CupsBackend::printFile(const QString &printer, const QString &file, const QString &title)
{
    prepareThread();
    const int job = cupsPrintFile2(CUPS_HTTP_DEFAULT, printer.toUtf8().constData(), file.toUtf8().constData(),
                                   title.toUtf8().constData(), 0, nullptr);
    if (job > 0)
        return {};
    const QString error = lastError();
    return error.isEmpty() ? QCoreApplication::translate("CupsBackend", "Impossible d’envoyer la page de test.") : error;
}

QList<PrinterBackend::Device> CupsBackend::discover(int timeoutSeconds)
{
    prepareThread();
    QList<Device> devices;
    const auto found = [](const char *deviceClass, const char *, const char *info, const char *makeModel,
                          const char *uri, const char *, void *data) {
        static_cast<QList<Device> *>(data)->append(Device {
            QString::fromUtf8(uri),
            QString::fromUtf8(info),
            QString::fromUtf8(makeModel),
            QString::fromUtf8(deviceClass),
        });
    };
    // Obsolète pour CUPS 3, mais seul moyen avec CUPS 2.4 de voir aussi
    // les imprimantes USB ; le filtrage des URI se fait dans PrinterSettings
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    cupsGetDevices(CUPS_HTTP_DEFAULT, timeoutSeconds, CUPS_INCLUDE_ALL, CUPS_EXCLUDE_NONE, found, &devices);
#pragma GCC diagnostic pop
    return devices;
}

QString CupsBackend::add(const QString &name, const QString &uri, const QString &info, const QString &location)
{
    prepareThread();
    ipp_t *request = adminRequest(IPP_OP_CUPS_ADD_MODIFY_PRINTER, name);
    ippAddString(request, IPP_TAG_PRINTER, IPP_TAG_URI, "device-uri", nullptr, uri.toUtf8().constData());
    // Sans pilote : CUPS interroge l'imprimante (IPP Everywhere, AirPrint)
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAME, "ppd-name", nullptr, "everywhere");
    if (!info.isEmpty())
        ippAddString(request, IPP_TAG_PRINTER, IPP_TAG_TEXT, "printer-info", nullptr, info.toUtf8().constData());
    if (!location.isEmpty())
        ippAddString(request, IPP_TAG_PRINTER, IPP_TAG_TEXT, "printer-location", nullptr, location.toUtf8().constData());
    ippAddBoolean(request, IPP_TAG_PRINTER, "printer-is-accepting-jobs", 1);
    ippAddInteger(request, IPP_TAG_PRINTER, IPP_TAG_ENUM, "printer-state", IPP_PSTATE_IDLE);
    const QString error = send(request);
    if (error.isEmpty())
        return {};
    return QCoreApplication::translate("CupsBackend", "Impossible d’ajouter cette imprimante sans pilote : %1").arg(error);
}
