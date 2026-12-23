#include "desktopcapabilities.h"

#include "applauncher.h"
#include "controls/appcontrolsclient.h"
#include "controls/appremote.h"
#include "core/controls.h"
#include "homeinfo.h"
#include "eventstore.h"
#include "launchersearch.h"
#include "notestore.h"

#include <QProcess>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QUuid>
#include <QFileInfo>
#include <QLocale>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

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
    m_core = &core;
    Capability agenda;
    agenda.id = u"desktop.agenda"_s;
    agenda.title = tr("Agenda");
    agenda.kinds = { u"agenda"_s };
    agenda.run = [this](const Intent &intent) { return runAgenda(intent); };
    agenda.answer = [this](const Intent &intent) { return answerAgenda(intent); };
    core.add(agenda);
    core.watch(m_sources.home, &HomeInfo::nextEventChanged);

    Capability pdf;
    pdf.id = u"desktop.pdf"_s;
    pdf.title = tr("PDF");
    pdf.kinds = { u"pdfpage"_s, u"pdfsearch"_s };
    pdf.run = [this](const Intent &intent) { return runPdf(intent); };
    pdf.answer = [this](const Intent &intent) { return answerPdf(intent); };
    pdf.prepare = [this](const Intent &) { m_sources.pdf->refreshPdf(); };
    core.add(pdf);
    core.watch(m_sources.pdf, &AppRemote::pdfChanged);

    registerAppControls(core);

    Capability extract;
    extract.id = u"desktop.archive"_s;
    extract.title = tr("Archives");
    extract.kinds = { u"extract"_s, u"archive.extract"_s };
    extract.run = [this](const Intent &intent) { return runExtract(intent); };
    extract.answer = [this](const Intent &intent) { return answerExtract(intent); };
    core.add(extract);
    core.watch(m_sources.search, &LauncherSearch::filesChanged);

    // Le même moteur que la ligne « = » de la barre, pour Airi et les autres
    Capability calculator;
    calculator.id = u"desktop.calculator"_s;
    calculator.title = tr("Calculatrice");
    calculator.kinds = { u"calculate"_s };
    calculator.run = [this](const Intent &intent) {
        const QString value = m_sources.search->calculate(intent.value);
        return value.isEmpty() ? failure(tr("Je n’arrive pas à faire ce calcul."))
                               : ActionResult { u"%1 = %2"_s.arg(LauncherSearch::spoken(intent.value), value) };
    };
    core.add(calculator);

    // Notes, rendez-vous et photos : les applications répondent à la barre
    // sans ouvrir de fenêtre
    Capability notes;
    notes.id = u"desktop.notes"_s;
    notes.title = tr("Notes");
    notes.kinds = { u"note.add"_s, u"note.list"_s, u"note.find"_s, u"note.remove"_s };
    notes.run = [this](const Intent &intent) { return runNotes(intent); };
    notes.answer = [this](const Intent &intent) { return answerNotes(intent); };
    core.add(notes);
    core.watch(m_sources.notes, &NoteStore::changed);

    // Un tableau ou une page neufs : l'Atelier ouvre sa surface, rien n'est
    // écrit avant qu'on y tape
    Capability tables;
    tables.id = u"desktop.tables"_s;
    tables.title = tr("Tableaux");
    tables.kinds = { u"table.new"_s, u"page.new"_s, u"table.sort"_s, u"table.column"_s, u"table.count"_s,
                     u"table.filter"_s, u"table.export"_s, u"table.undo"_s };
    tables.answer = [this](const Intent &intent) { return answerTable(intent); };
    tables.run = [this](const Intent &intent) {
        if (intent.kind == "page.new"_L1) {
            const QString name = intent.value.simplified();
            if (!QProcess::startDetached(u"nashi-workshop"_s, { u"--new-page=%1"_s.arg(name) }))
                return failure(tr("La page ne s’ouvre pas."));
            return ActionResult { name.isEmpty() ? tr("Nouvelle page") : tr("Nouvelle page « %1 »").arg(name) };
        }
        if (intent.kind != "table.new"_L1)
            return runTable(intent);
        const QString name = intent.value.simplified();
        if (!QProcess::startDetached(u"nashi-workshop"_s, { u"--new-table=%1"_s.arg(name) }))
            return failure(tr("Le tableau ne s’ouvre pas."));
        return ActionResult { name.isEmpty() ? tr("Nouveau tableau") : tr("Nouveau tableau « %1 »").arg(name) };
    };
    core.add(tables);

    Capability events;
    events.id = u"desktop.events"_s;
    events.title = tr("Agenda");
    events.kinds = { u"event.add"_s, u"event.remove"_s };
    events.run = [this](const Intent &intent) { return runEvent(intent); };
    events.answer = [this](const Intent &intent) { return answerEvent(intent); };
    core.add(events);

    Capability photos;
    photos.id = u"desktop.photos"_s;
    photos.title = tr("Photos");
    photos.kinds = { u"photos.recent"_s };
    photos.run = [this](const Intent &intent) { return runPhotos(intent); };
    photos.answer = [this](const Intent &intent) { return answerPhotos(intent); };
    core.add(photos);
}

namespace {

QString firstLine(const QString &text)
{
    return text.section(u'\n', 0, 0).simplified();
}

// Titre d'une note d'après son texte : sa première ligne, raccourcie
QString noteTitle(const QString &text)
{
    const QString line = firstLine(text);
    return line.size() > 40 ? line.left(39).trimmed() + u"…"_s : line;
}

}

QVariantList DesktopCapabilities::answerNotes(const Intent &intent) const
{
    const QString open = u"app.id"_s;
    const QString app = u"org.nashi.Notes"_s;
    if (intent.kind == "note.add"_L1) {
        const QString text = intent.value.simplified();
        return { row(u"app-notes"_s, tr("Créer la note « %1 »").arg(text), tr("Notes"), intent.kind, intent.value) };
    }
    const QVariantList found = m_sources.notes->notes(intent.kind == "note.find"_L1 ? intent.value : QString());
    if (found.isEmpty())
        return { row(u"app-notes"_s, intent.kind == "note.find"_L1 ? tr("Aucune note ne parle de « %1 »").arg(intent.value)
                                                                      : tr("Aucune note pour l’instant"),
                     tr("Notes"), open, app) };
    QVariantList rows;
    for (int i = 0; i < found.size() && i < 5; ++i) {
        const QVariantMap note = found.at(i).toMap();
        const QString title = note.value(u"title"_s).toString();
        const QString body = firstLine(note.value(u"text"_s).toString());
        rows.append(row(u"app-notes"_s, title.isEmpty() ? body : title,
                        QDateTime::fromMSecsSinceEpoch(note.value(u"updated"_s).toLongLong()).toString(u"d MMM · HH:mm"_s),
                        open, app));
    }
    return rows;
}

ActionResult DesktopCapabilities::runNotes(const Intent &intent)
{
    NoteStore &store = *m_sources.notes;
    if (intent.kind == "note.remove"_L1)
        return store.remove(intent.value) ? ActionResult { tr("Note supprimée.") } : failure(tr("Je ne retrouve pas cette note."));
    if (intent.kind != "note.add"_L1) {
        const QVariantList rows = answerNotes(intent);
        return describe(rows.mid(0, 5));
    }
    const QString text = intent.value.trimmed();
    if (text.isEmpty())
        return failure(tr("Quelle note ?"));
    const QString id = store.save({}, noteTitle(text), text);
    if (id.isEmpty())
        return failure(store.error().isEmpty() ? tr("Je n’ai pas pu écrire la note.") : store.error());
    ActionResult result { tr("Note créée : %1").arg(noteTitle(text)) };
    result.undoKind = u"note.remove"_s;
    result.undoValue = id;
    return result;
}

namespace {

const QStringList &weekdayNames()
{
    // Lundi = 1 … dimanche = 7 ; français puis anglais
    static const QStringList names {
        u"lundi|monday"_s, u"mardi|tuesday"_s, u"mercredi|wednesday"_s, u"jeudi|thursday"_s,
        u"vendredi|friday"_s, u"samedi|saturday"_s, u"dimanche|sunday"_s
    };
    return names;
}

}

DesktopCapabilities::EventDraft DesktopCapabilities::parseEvent(const QString &text, const QDate &today)
{
    const auto options = QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption;
    QString rest = u" "_s + text.simplified() + u" "_s;
    EventDraft draft;
    draft.date = today;

    // L'heure : « à 14h », « 14h30 », « at 3 pm », « 9:15 »
    static const QRegularExpression timeRule(
        uR"((?:^|\s)(?:(?:a|à|at)\s+)?(\d{1,2})\s*(?:h|:)\s*(\d{2})?(?=\s)|(?:^|\s)(?:at\s+)?(\d{1,2})\s*(am|pm)(?=\s))"_s, options);
    const QRegularExpressionMatch time = timeRule.match(rest);
    if (time.hasMatch()) {
        int hour = !time.captured(1).isEmpty() ? time.captured(1).toInt() : time.captured(3).toInt();
        const int minute = time.captured(2).toInt();
        const QString meridiem = time.captured(4).toLower();
        if (meridiem == "pm"_L1 && hour < 12)
            hour += 12;
        if (meridiem == "am"_L1 && hour == 12)
            hour = 0;
        if (hour < 24 && minute < 60) {
            draft.time = QStringLiteral("%1:%2").arg(hour, 2, 10, QLatin1Char('0')).arg(minute, 2, 10, QLatin1Char('0'));
            rest.remove(time.capturedStart(), time.capturedLength());
            rest.insert(time.capturedStart(), u" "_s);
        }
    }

    // Le jour : aujourd'hui, demain, après-demain, un jour de la semaine
    static const QRegularExpression after(uR"((?:^|\s)(?:apr[eè]s[- ]demain|day after tomorrow)(?=\s))"_s, options);
    static const QRegularExpression tomorrow(uR"((?:^|\s)(?:demain|tomorrow)(?=\s))"_s, options);
    static const QRegularExpression todayRule(uR"((?:^|\s)(?:aujourd['’]?hui|today|ce soir|tonight)(?=\s))"_s, options);
    QRegularExpressionMatch day = after.match(rest);
    if (day.hasMatch()) {
        draft.date = today.addDays(2);
    } else if ((day = tomorrow.match(rest)).hasMatch()) {
        draft.date = today.addDays(1);
    } else if ((day = todayRule.match(rest)).hasMatch()) {
        draft.date = today;
    } else {
        for (int i = 0; i < weekdayNames().size(); ++i) {
            const QRegularExpression weekday(uR"((?:^|\s)(?:(?:ce|le|ce prochain|next|on)\s+)?()"_s + weekdayNames().at(i) + uR"()(?=\s))"_s, options);
            day = weekday.match(rest);
            if (day.hasMatch()) {
                int ahead = (i + 1) - today.dayOfWeek();
                if (ahead <= 0)
                    ahead += 7;
                draft.date = today.addDays(ahead);
                break;
            }
        }
    }
    if (day.hasMatch()) {
        rest.remove(day.capturedStart(), day.capturedLength());
        rest.insert(day.capturedStart(), u" "_s);
    }

    // Ce qui reste est le titre, sans les petits mots du début
    static const QRegularExpression lead(uR"(^(?:(?:pour|de|le|la|à|a|for|about|called|named)(?=\s|$)|d['’]|[:\-])\s*)"_s, options);
    QString title = rest.simplified();
    for (QString before; before != title;) {
        before = title;
        title.remove(lead);
    }
    draft.title = title.simplified();
    if (!draft.title.isEmpty())
        draft.title[0] = draft.title.at(0).toUpper();
    return draft;
}

QVariantList DesktopCapabilities::answerEvent(const Intent &intent) const
{
    if (intent.kind != "event.add"_L1)
        return {};
    const EventDraft draft = parseEvent(intent.value, QDate::currentDate());
    if (draft.title.isEmpty())
        return { row(u"app-calendar"_s, tr("Quel rendez-vous ?"), tr("Agenda")) };
    const QString when = QLocale().toString(draft.date, u"dddd d MMMM"_s)
        + (draft.time.isEmpty() ? tr(" · toute la journée") : u" · "_s + draft.time);
    return { row(u"app-calendar"_s, tr("Ajouter « %1 »").arg(draft.title), when, intent.kind, intent.value) };
}

ActionResult DesktopCapabilities::runEvent(const Intent &intent)
{
    EventStore &events = *m_sources.home->events();
    if (intent.kind == "event.remove"_L1)
        return events.remove(intent.value) ? ActionResult { tr("Rendez-vous supprimé.") } : failure(tr("Je ne retrouve pas ce rendez-vous."));
    const EventDraft draft = parseEvent(intent.value, QDate::currentDate());
    if (draft.title.isEmpty())
        return failure(tr("Quel rendez-vous ?"));
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QVariantMap event {
        { u"id"_s, id }, { u"title"_s, draft.title }, { u"date"_s, draft.date.toString(Qt::ISODate) },
        { u"time"_s, draft.time }, { u"color"_s, u"#C5B5FF"_s }, { u"note"_s, QString() }
    };
    if (!events.save(event))
        return failure(events.error().isEmpty() ? tr("Je n’ai pas pu écrire l’agenda.") : events.error());
    m_sources.home->refresh(QDateTime::currentDateTime());
    ActionResult result { tr("%1 : %2%3.").arg(QLocale().toString(draft.date, u"dddd d MMMM"_s), draft.title,
                                              draft.time.isEmpty() ? QString() : u" · "_s + draft.time) };
    result.undoKind = u"event.remove"_s;
    result.undoValue = id;
    return result;
}

namespace {

// Les images les plus récentes du dossier Images, sous-dossiers compris
QList<QFileInfo> latestPictures(int count)
{
    static const QStringList filters { u"*.png"_s, u"*.jpg"_s, u"*.jpeg"_s, u"*.webp"_s, u"*.gif"_s, u"*.bmp"_s, u"*.avif"_s };
    QList<QFileInfo> found;
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QDirIterator it(folder, filters, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext() && found.size() < 2000) {
        it.next();
        found.append(it.fileInfo());
    }
    std::sort(found.begin(), found.end(), [](const QFileInfo &a, const QFileInfo &b) {
        return a.lastModified() > b.lastModified();
    });
    return found.mid(0, count);
}

}

QVariantList DesktopCapabilities::answerPhotos(const Intent &) const
{
    const QList<QFileInfo> pictures = latestPictures(5);
    if (pictures.isEmpty())
        return { row(u"app-photos"_s, tr("Aucune photo dans Images"), tr("Photos"), u"app.id"_s, u"org.nashi.Reader"_s) };
    QVariantList rows;
    for (const QFileInfo &picture : pictures)
        rows.append(row(u"app-photos"_s, picture.fileName(), picture.lastModified().toString(u"d MMM · HH:mm"_s),
                        u"file.path"_s, picture.absoluteFilePath()));
    return rows;
}

ActionResult DesktopCapabilities::runPhotos(const Intent &intent)
{
    return describe(answerPhotos(intent));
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

// Ce que la ligne propose pour le tableau ou la page ouverts ; « table.new »
// et « page.new » gardent leur ligne ordinaire
QVariantList DesktopCapabilities::answerTable(const Intent &intent) const
{
    if (intent.kind == "table.new"_L1 || intent.kind == "page.new"_L1 || intent.kind == "table.undo"_L1)
        return {};
    const TableClient::State table = m_sources.table->current();
    const bool page = table.kind == "page"_L1;
    const QString app = page ? tr("Page") : tr("Tableau");
    if (table.name.isEmpty())
        return { row(u"file-text"_s, tr("Aucun tableau ouvert"), app) };
    const QString value = intent.value.simplified();
    // Une page s'exporte, le reste est affaire de tableau
    if (page && intent.kind != "table.export"_L1)
        return { row(u"file-text"_s, tr("%1 n’est pas un tableau").arg(table.name), app) };
    if (!page && intent.kind == "table.export"_L1 && (value == "word"_L1 || value == "docx"_L1))
        return { row(u"file-text"_s, tr("%1 est un tableau : excel, pdf ou csv").arg(table.name), app) };
    QString title;
    if (intent.kind == "table.sort"_L1) {
        const int column = TableClient::column(table.columns, value);
        if (column < 0)
            return { row(u"file-text"_s, tr("Pas de colonne « %1 » dans %2").arg(value, table.name), app) };
        title = tr("Trier %1 par %2").arg(table.name, table.columns.at(column));
    } else if (intent.kind == "table.column"_L1) {
        title = value.isEmpty() ? tr("Ajouter une colonne à %1").arg(table.name)
                                : tr("Ajouter la colonne « %1 » à %2").arg(value, table.name);
    } else if (intent.kind == "table.count"_L1) {
        // La réponse est dans la ligne elle-même ; Entrée montre les lignes
        const bool all = TableClient::column({ u"lignes"_s, u"rows"_s }, value) >= 0;
        const int found = all ? int(table.rows.size()) : TableClient::count(table.rows, value);
        return { row(u"file-text"_s, tr("%1 dans %2 · « %3 »").arg(found).arg(table.name, value), app,
                     u"table.filter"_s, all ? QString() : value) };
    } else if (intent.kind == "table.filter"_L1) {
        title = value.isEmpty() ? tr("Montrer toutes les lignes de %1").arg(table.name)
                                : tr("Ne montrer que « %1 » dans %2").arg(value, table.name);
    } else {
        title = tr("Exporter %1 en %2").arg(table.name, value);
    }
    return { row(u"file-text"_s, title, app, intent.kind, value) };
}

ActionResult DesktopCapabilities::runTable(const Intent &intent)
{
    const TableClient::State table = m_sources.table->current();
    if (table.name.isEmpty())
        return failure(tr("Aucun tableau ouvert."));
    const QString value = intent.value.simplified();
    if (table.kind == "page"_L1 && intent.kind != "table.export"_L1 && intent.kind != "table.undo"_L1)
        return failure(tr("%1 n’est pas un tableau.").arg(table.name));
    if (table.kind != "page"_L1 && intent.kind == "table.export"_L1 && (value == "word"_L1 || value == "docx"_L1))
        return failure(tr("%1 est un tableau : excel, pdf ou csv.").arg(table.name));
    TableClient &client = *m_sources.table;
    if (intent.kind == "table.undo"_L1) {
        // Le tableau qui a été changé, s'il est encore là
        client.ask(value.isEmpty() ? table.service : value, u"undo"_s, {});
        return { tr("Annulé.") };
    }
    if (intent.kind == "table.count"_L1)
        return { answerTable(intent).value(0).toMap().value(u"title"_s).toString() };
    if (intent.kind == "table.filter"_L1) {
        client.ask(table.service, u"filter"_s, value);
        return { value.isEmpty() ? tr("Toutes les lignes.") : tr("Seulement « %1 ».").arg(value) };
    }
    if (intent.kind == "table.export"_L1) {
        client.ask(table.service, u"export"_s, value);
        return { tr("J’exporte %1.").arg(table.name) };
    }
    ActionResult result;
    if (intent.kind == "table.sort"_L1) {
        const int column = TableClient::column(table.columns, value);
        if (column < 0)
            return failure(tr("Pas de colonne « %1 ».").arg(value));
        client.ask(table.service, u"sort"_s, QString::number(column));
        result.message = tr("Trié par %1.").arg(table.columns.at(column));
    } else {
        client.ask(table.service, u"column"_s, value);
        result.message = tr("Colonne ajoutée à %1.").arg(table.name);
    }
    result.undoKind = u"table.undo"_s;
    result.undoValue = table.service;
    return result;
}

namespace {

// Les gestes d'une app reviennent à elle seule : chaque « kind » qu'elle
// déclare devient une demande qui porte son nom, son instance et le kind.
// « control » (ouvrir un autre contrôle du bureau) reste tel quel
QVariantMap localized(QVariantMap part, const AppControlsClient::Entry &entry)
{
    const auto local = [&entry](const QString &kind) {
        return kind.isEmpty() || kind == "control"_L1 ? kind : AppControlsClient::kind(entry, kind);
    };
    for (const QString &key : { u"set"_s, u"setOn"_s, u"setOff"_s }) {
        if (part.contains(key))
            part.insert(key, local(part.value(key).toString()));
    }
    for (const QString &list : { u"options"_s, u"items"_s, u"actions"_s }) {
        if (!part.contains(list))
            continue;
        QVariantList rows;
        for (const QVariant &row : part.value(list).toList()) {
            QVariantMap map = row.toMap();
            map.insert(u"kind"_s, local(map.value(u"kind"_s).toString()));
            // Une action de l'interface (« password:… ») n'est pas à une app
            map.remove(u"ui"_s);
            rows.append(map);
        }
        part.insert(list, rows);
    }
    return part;
}

}

void DesktopCapabilities::registerAppControls(NashiCore &core)
{
    if (!m_sources.appControls)
        return;
    publishAppControls();
    QObject::connect(m_sources.appControls, &AppControlsClient::changed, m_sources.appControls, [this] { publishAppControls(); });
    core.watch(m_sources.appControls, &AppControlsClient::changed);
}

void DesktopCapabilities::publishAppControls()
{
    AppControlsClient &client = *m_sources.appControls;
    Capability apps;
    apps.id = u"desktop.appcontrols"_s;
    apps.title = tr("Contrôles des applications");
    apps.kinds = { QString::fromLatin1(AppControlsClient::KindPrefix) };
    QStringList seen;
    for (const AppControlsClient::Entry &entry : client.entries()) {
        if (seen.contains(entry.name))
            continue;
        seen.append(entry.name);
        apps.controls.append({ entry.name, entry.title.isEmpty() ? entry.name : entry.title,
                               { QString::fromLatin1(AppControlsClient::KindPrefix) + entry.name + u'.' } });
    }
    apps.control = [&client](const QString &name) {
        const AppControlsClient::Entry entry = client.entry(name);
        QVariantList parts;
        for (const QVariant &part : entry.parts)
            parts.append(localized(part.toMap(), entry));
        return parts;
    };
    apps.run = [&client](const Intent &intent) {
        const auto [service, kind] = AppControlsClient::split(intent.kind);
        if (service.isEmpty() || kind.isEmpty())
            return failure(tr("Ce réglage n’existe plus."));
        client.activate(service, kind, intent.value);
        return ActionResult { tr("C’est fait.") };
    };
    // Une app peut avoir déclaré quelque chose depuis : relire avant de montrer
    apps.prepare = [&client](const Intent &) { client.refresh(); };
    apps.prepareAnyControl = true;
    m_core->add(apps);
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
