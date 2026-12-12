#include "desktopcapabilities.h"

#include "applauncher.h"
#include "controls/appremote.h"
#include "controls/busyprocess.h"
#include "homeinfo.h"
#include "launchersearch.h"

#include <QRegularExpression>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

QVariantMap row(const QString &glyph, const QString &title, const QString &subtitle,
                const QString &kind = {}, const QString &value = {})
{
    return { { u"glyph"_s, glyph }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, QString() } };
}

ActionResult failure(const QString &message)
{
    ActionResult result { message };
    result.failed = true;
    return result;
}

// Les titres des lignes, une par ligne : ce qu'Airi répond à la même demande
ActionResult describe(const QVariantList &rows)
{
    QStringList lines;
    for (const QVariant &entry : rows)
        lines.append(entry.toMap().value(u"title"_s).toString());
    return { lines.join(u'\n') };
}

}

DesktopCapabilities::DesktopCapabilities(const Sources &sources)
    : m_sources(sources)
{
}

// Archives parmi les fichiers trouvés (« extrais icones »)
bool DesktopCapabilities::isArchive(const QString &name)
{
    static const QRegularExpression pattern(
        uR"(\.(zip|tar|tar\.(gz|xz|bz2|zst)|tgz|txz|tbz2|7z|rar|gz|xz|bz2|zst)$)"_s,
        QRegularExpression::CaseInsensitiveOption);
    return pattern.match(name).hasMatch();
}

void DesktopCapabilities::registerIn(NashiCore &core)
{
    Capability agenda;
    agenda.id = u"desktop.agenda"_s;
    agenda.title = tr("Agenda");
    agenda.kinds = { u"agenda"_s };
    agenda.run = [this](const Intent &intent) { return runAgenda(intent); };
    agenda.answer = [this](const Intent &intent) { return answerAgenda(intent); };
    core.add(agenda);
    core.watch(m_sources.home, &HomeInfo::nextEventChanged);

    Capability system;
    system.id = u"desktop.system"_s;
    system.title = tr("Système");
    system.kinds = { u"system"_s };
    system.run = [this](const Intent &intent) { return runSystem(intent); };
    system.answer = [this](const Intent &intent) { return answerSystem(intent); };
    core.add(system);

    // Terminer un processus demande toujours un oui
    Capability process;
    process.id = u"desktop.process"_s;
    process.title = tr("Processus");
    process.kinds = { u"process.terminate"_s };
    process.sensitive = { u"process.terminate"_s };
    process.question = [](const Intent &) { return tr("Terminer ce processus ? (oui / non)"); };
    process.run = [this](const Intent &) {
        return m_sources.busy->terminate() ? ActionResult { tr("Processus terminé.") }
                                           : failure(tr("Je ne peux pas terminer ce processus."));
    };
    core.add(process);
    core.watch(m_sources.busy, &BusyProcess::changed);

    Capability pdf;
    pdf.id = u"desktop.pdf"_s;
    pdf.title = tr("PDF");
    pdf.kinds = { u"pdfpage"_s, u"pdfsearch"_s };
    pdf.run = [this](const Intent &intent) { return runPdf(intent); };
    pdf.answer = [this](const Intent &intent) { return answerPdf(intent); };
    pdf.prepare = [this](const Intent &) { m_sources.pdf->refreshPdf(); };
    core.add(pdf);
    core.watch(m_sources.pdf, &AppRemote::pdfChanged);

    Capability extract;
    extract.id = u"desktop.archive"_s;
    extract.title = tr("Archives");
    extract.kinds = { u"extract"_s, u"archive.extract"_s };
    extract.run = [this](const Intent &intent) { return runExtract(intent); };
    extract.answer = [this](const Intent &intent) { return answerExtract(intent); };
    core.add(extract);
    core.watch(m_sources.search, &LauncherSearch::filesChanged);
}

QVariantList DesktopCapabilities::answerAgenda(const Intent &) const
{
    const QString open = u"app.id"_s;
    const QString calendar = u"org.nashi.Calendar"_s;
    const QVariantList events = m_sources.home->todayEvents();
    if (events.isEmpty())
        return { row(u"app-calendar"_s, tr("Rien de prévu aujourd’hui"), tr("Agenda"), open, calendar) };
    QVariantList rows;
    for (int i = 0; i < events.size() && i < 5; ++i) {
        const QVariantMap event = events.at(i).toMap();
        const QString time = event.value(u"time"_s).toString();
        rows.append(row(u"app-calendar"_s, event.value(u"title"_s).toString(),
                        time.isEmpty() ? tr("Aujourd’hui · toute la journée") : tr("Aujourd’hui · %1").arg(time),
                        open, calendar));
    }
    return rows;
}

ActionResult DesktopCapabilities::runAgenda(const Intent &intent)
{
    return describe(answerAgenda(intent));
}

QVariantList DesktopCapabilities::answerSystem(const Intent &) const
{
    const BusyProcess &busy = *m_sources.busy;
    if (busy.name().isEmpty())
        return { row(u"app-monitor"_s, tr("Mesure en cours…"), tr("Système")) };
    QVariantList rows { row(u"app-monitor"_s,
                            tr("%1 utilise le plus : %2 %").arg(busy.name()).arg(qRound(busy.cpu())),
                            tr("Ouvrir le Moniteur"), u"app.id"_s, u"org.nashi.Monitor"_s) };
    if (busy.canTerminate())
        rows.append(row(u"action-warning"_s, tr("Terminer %1").arg(busy.name()), tr("Système"), u"process.terminate"_s));
    return rows;
}

ActionResult DesktopCapabilities::runSystem(const Intent &intent)
{
    // Pour Airi : seulement le titre du premier résultat
    const QVariantList rows = answerSystem(intent);
    return describe(rows.mid(0, 1));
}

QVariantList DesktopCapabilities::answerPdf(const Intent &intent) const
{
    const AppRemote &pdf = *m_sources.pdf;
    if (pdf.pdfName().isEmpty())
        return { row(u"app-pdf"_s, tr("Aucun PDF ouvert"), tr("PDF")) };
    if (intent.kind == "pdfpage"_L1) {
        const int page = pdf.pdfPages() > 0 ? qBound(1, intent.value.toInt(), pdf.pdfPages()) : intent.value.toInt();
        return { row(u"app-pdf"_s, tr("Aller à la page %1 de %2").arg(page).arg(pdf.pdfName()), tr("PDF"),
                     intent.kind, QString::number(page)) };
    }
    return { row(u"app-pdf"_s, tr("Chercher « %1 » dans %2").arg(intent.value, pdf.pdfName()), tr("PDF"),
                 intent.kind, intent.value) };
}

ActionResult DesktopCapabilities::runPdf(const Intent &intent)
{
    AppRemote &pdf = *m_sources.pdf;
    pdf.refreshPdf();
    if (pdf.pdfName().isEmpty())
        return failure(tr("Aucun PDF ouvert."));
    if (intent.kind == "pdfpage"_L1) {
        const int page = pdf.pdfPages() > 0 ? qBound(1, intent.value.toInt(), pdf.pdfPages()) : intent.value.toInt();
        pdf.pdfGoToPage(page);
        return { tr("Page %1.").arg(page) };
    }
    pdf.pdfSearch(intent.value);
    return { tr("Je cherche « %1 ».").arg(intent.value) };
}

QVariantList DesktopCapabilities::answerExtract(const Intent &intent) const
{
    if (intent.kind != "extract"_L1)
        return {};
    QVariantList rows;
    for (const QVariant &entry : m_sources.search->files()) {
        const QVariantMap file = entry.toMap();
        if (file.value(u"isDir"_s).toBool() || !isArchive(file.value(u"name"_s).toString()))
            continue;
        rows.append(row(u"file-archive"_s, tr("Extraire %1 ici").arg(file.value(u"name"_s).toString()),
                        file.value(u"folder"_s).toString(), u"archive.extract"_s, file.value(u"path"_s).toString()));
        if (rows.size() == 4)
            break;
    }
    if (!rows.isEmpty())
        return rows;
    return { row(u"file-archive"_s, m_sources.search->searchingFiles() ? tr("Recherche de l’archive…")
                                                                         : tr("Aucune archive nommée « %1 »").arg(intent.value),
                 tr("Archive")) };
}

ActionResult DesktopCapabilities::runExtract(const Intent &intent)
{
    if (intent.kind == "archive.extract"_L1) {
        m_sources.launcher->extractArchive(intent.value);
        return { tr("J’extrais l’archive.") };
    }
    return failure(tr("Dis-moi laquelle : passe par la barre « Demande » pour choisir l’archive."));
}
