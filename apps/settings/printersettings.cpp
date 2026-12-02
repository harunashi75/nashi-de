#include "printersettings.h"

#include "settingscommand.h"

#include <QDesktopServices>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QVariantMap>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
bool containsId(const QVariantList &items, const QString &id)
{
    return std::any_of(items.cbegin(), items.cend(), [&id](const QVariant &item) {
        return item.toMap().value(u"id"_s) == id;
    });
}
}

void PrinterSettings::refresh()
{
    if (m_busy || m_reading)
        return;
    m_reading = true;
    const auto revision = m_revision;

    SettingsCommand::run(this, u"lpstat"_s, {u"-r"_s, u"-p"_s, u"-d"_s, u"-W"_s, u"not-completed"_s, u"-o"_s},
        [this, revision](SettingsCommand::Result result) {
        m_reading = false;
        if (m_busy)
            return;
        if (revision != m_revision) {
            refresh();
            return;
        }

        QVariantList printers;
        QVariantList jobs;
        QString defaultPrinter;
        bool available = false;
        static const QRegularExpression printer(u"^printer (\\S+) (.*)$"_s);
        static const QRegularExpression job(u"^([^\\s-]\\S*-\\d+)\\s+(\\S+)\\s+\\d+\\s+(.*)$"_s);

        for (const auto &line : QString::fromUtf8(result.output).split(u'\n', Qt::SkipEmptyParts)) {
            if (line == u"scheduler is running") {
                available = true;
            } else if (line.startsWith(u"system default destination:")) {
                defaultPrinter = line.section(u':', 1).trimmed();
            } else if (const auto match = printer.match(line); match.hasMatch()) {
                const auto name = match.captured(1);
                const auto state = match.captured(2);
                const auto status = state.startsWith(u"is idle") ? tr("Disponible")
                    : state.startsWith(u"now printing") ? tr("Impression en cours")
                    : state.startsWith(u"disabled") ? tr("Désactivée") : state;
                printers.append(QVariantMap{{u"id"_s, name}, {u"label"_s, name}, {u"status"_s, status}});
            } else if (const auto jobMatch = job.match(line); jobMatch.hasMatch()) {
                jobs.append(QVariantMap{{u"id"_s, jobMatch.captured(1)}, {u"owner"_s, jobMatch.captured(2)},
                                        {u"time"_s, jobMatch.captured(3)}});
            }
        }

        if (!m_ready || available != m_available || printers != m_printers || jobs != m_jobs || defaultPrinter != m_default) {
            m_ready = true;
            m_available = available;
            m_printers = std::move(printers);
            m_jobs = std::move(jobs);
            m_default = std::move(defaultPrinter);
            emit changed();
        }
    });
}

void PrinterSettings::setDefault(const QString &name)
{
    if (m_available && name != m_default && containsId(m_printers, name))
        command(u"lpoptions"_s, {u"-d"_s, name}, tr("Impossible de définir cette imprimante par défaut."));
}

void PrinterSettings::cancelJob(const QString &id)
{
    if (m_available && containsId(m_jobs, id))
        command(u"cancel"_s, {id}, tr("Impossible d’annuler cette tâche d’impression."));
}

void PrinterSettings::openManager()
{
    const auto shell = QStandardPaths::findExecutable(u"kcmshell6"_s);
    const auto module = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, u"kcm_printer_manager.desktop"_s);
    if (!shell.isEmpty() && !module.isEmpty() && QProcess::startDetached(shell, {u"kcm_printer_manager"_s}))
        return;
    const auto fallback = QStandardPaths::findExecutable(u"system-config-printer"_s);
    if (!fallback.isEmpty() && QProcess::startDetached(fallback, {}))
        return;
    if (m_available && QDesktopServices::openUrl(QUrl(u"http://localhost:631/admin/"_s)))
        return;

    emit failed(tr("Le gestionnaire d’imprimantes est indisponible."));
}

void PrinterSettings::command(const QString &program, const QStringList &args, const QString &error)
{
    if (m_busy)
        return;
    m_busy = true;
    ++m_revision;
    emit changed();
    SettingsCommand::run(this, program, args, [this, error](SettingsCommand::Result result) {
        m_busy = false;
        emit changed();
        if (!result.ok())
            emit failed(error);
        refresh();
    }, 12000);
}
