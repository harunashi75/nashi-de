#include "printersettings.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFutureWatcher>
#include <QLocale>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QPointer>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QVariantMap>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
QString printerStatus(const PrinterBackend::Printer &printer)
{
    if (printer.state == 5)
        return QObject::tr("En pause");
    if (!printer.accepting)
        return QObject::tr("Refuse les impressions");
    if (printer.state == 4)
        return QObject::tr("Impression en cours");
    return QObject::tr("Disponible");
}

QString jobStatus(int state)
{
    switch (state) {
    case 4:
        return QObject::tr("Retenue");
    case 5:
        return QObject::tr("En cours");
    case 6:
        return QObject::tr("Arrêtée");
    default:
        return QObject::tr("En attente");
    }
}

// Page de test Nashi : nom de l'imprimante, date, nuances et couleurs
bool writeTestPage(const QString &path, const QString &printer)
{
    QPdfWriter pdf(path);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setResolution(150);
    pdf.setTitle(QCoreApplication::translate("PrinterSettings", "Nashi — page de test"));
    pdf.setCreator(u"Nashi Settings"_s);

    QPainter painter;
    if (!painter.begin(&pdf))
        return false;
    const QRect page = painter.viewport();
    const int margin = page.width() / 12;
    QRect area = page.adjusted(margin, margin, -margin, -margin);

    QFont title = painter.font();
    title.setPixelSize(page.width() / 16);
    title.setBold(true);
    painter.setFont(title);
    painter.drawText(area, Qt::AlignTop | Qt::AlignLeft, QCoreApplication::translate("PrinterSettings", "Page de test"));

    QFont body = painter.font();
    body.setPixelSize(page.width() / 40);
    body.setBold(false);
    painter.setFont(body);
    const QString details = QCoreApplication::translate("PrinterSettings", "Imprimante : %1\nImprimée le %2\nEnvoyée par Nashi Settings").arg(
        printer, QLocale().toString(QDateTime::currentDateTime(), QLocale::ShortFormat));
    area.setTop(area.top() + page.width() / 10);
    painter.drawText(area, Qt::AlignTop | Qt::AlignLeft | Qt::TextWordWrap, details);

    // Dégradé de gris et couleurs primaires
    const int top = area.top() + page.width() / 5;
    const int steps = 10;
    const int width = area.width() / steps;
    for (int i = 0; i < steps; ++i)
        painter.fillRect(area.left() + i * width, top, width, width, QColor::fromHsv(0, 0, 255 * i / (steps - 1)));
    painter.setPen(QPen(Qt::black, 2));
    painter.drawRect(area.left(), top, width * steps, width);
    const QList<QColor> colors { Qt::cyan, Qt::magenta, Qt::yellow, Qt::black, Qt::red, Qt::green, Qt::blue };
    const int colorWidth = area.width() / int(colors.size());
    for (int i = 0; i < colors.size(); ++i)
        painter.fillRect(area.left() + i * colorWidth, top + width * 2, colorWidth, width * 2, colors.at(i));

    // Cadre : les bords doivent être visibles sur la feuille
    painter.setPen(QPen(Qt::black, 3));
    painter.drawRect(page.adjusted(margin / 2, margin / 2, -margin / 2, -margin / 2));
    return painter.end();
}
}

PrinterSettings::PrinterSettings(QObject *parent)
    : PrinterSettings(std::make_shared<CupsBackend>(), parent)
{
}

PrinterSettings::PrinterSettings(std::shared_ptr<PrinterBackend> backend, QObject *parent)
    : QObject(parent)
    , m_backend(std::move(backend))
{
}

template<typename T>
void PrinterSettings::inBackground(std::function<T()> work, std::function<void(T)> then)
{
    auto *watcher = new QFutureWatcher<T>(this);
    connect(watcher, &QFutureWatcher<T>::finished, this, [watcher, then] {
        watcher->deleteLater();
        then(watcher->result());
    });
    watcher->setFuture(QtConcurrent::run(std::move(work)));
}

void PrinterSettings::refresh()
{
    if (m_reading)
        return;
    m_reading = true;
    auto backend = m_backend;
    inBackground<PrinterBackend::Snapshot>([backend] { return backend->read(); },
                                           [this](PrinterBackend::Snapshot snapshot) {
                                               m_reading = false;
                                               apply(snapshot);
                                           });
}

void PrinterSettings::apply(const PrinterBackend::Snapshot &snapshot)
{
    QVariantList printers;
    for (const auto &printer : snapshot.printers) {
        printers.append(QVariantMap {
            { u"id"_s, printer.name },
            { u"label"_s, printer.info.isEmpty() ? printer.name : printer.info },
            { u"location"_s, printer.location },
            { u"makeModel"_s, printer.makeModel },
            { u"uri"_s, printer.uri },
            { u"status"_s, printerStatus(printer) },
            { u"paused"_s, printer.state == 5 },
            { u"isDefault"_s, printer.name == snapshot.defaultPrinter },
        });
    }

    QVariantList jobs;
    for (const auto &job : snapshot.jobs) {
        jobs.append(QVariantMap {
            { u"id"_s, job.id },
            { u"title"_s, job.title.isEmpty() ? tr("Document sans titre") : job.title },
            { u"printer"_s, job.printer },
            { u"owner"_s, job.user },
            { u"time"_s, QLocale().toString(QDateTime::fromSecsSinceEpoch(job.created), QLocale::ShortFormat) },
            { u"status"_s, jobStatus(job.state) },
        });
    }

    if (m_ready && snapshot.available == m_available && printers == m_printers && jobs == m_jobs
        && snapshot.defaultPrinter == m_default)
        return;
    m_ready = true;
    m_available = snapshot.available;
    m_printers = printers;
    m_jobs = jobs;
    m_default = snapshot.defaultPrinter;
    emit changed();
}

void PrinterSettings::action(const QString &name, std::function<QString()> work, const QString &message)
{
    if (m_busy)
        return;
    m_busy = true;
    emit changed();
    inBackground<QString>(std::move(work), [this, name, message](QString error) {
        m_busy = false;
        emit changed();
        if (error.isEmpty())
            emit done(name, message);
        else
            emit failed(error);
        refresh();
    });
}

void PrinterSettings::setDefault(const QString &name)
{
    if (!m_available || name == m_default)
        return;
    auto backend = m_backend;
    action(u"default"_s, [backend, name] { return backend->setDefault(name); });
}

void PrinterSettings::cancelJob(int id)
{
    auto backend = m_backend;
    action(u"cancel"_s, [backend, id] { return backend->cancelJob(id); });
}

void PrinterSettings::setPaused(const QString &name, bool paused)
{
    auto backend = m_backend;
    action(paused ? u"pause"_s : u"resume"_s, [backend, name, paused] { return backend->setPaused(name, paused); });
}

void PrinterSettings::remove(const QString &name)
{
    auto backend = m_backend;
    action(u"remove"_s, [backend, name] { return backend->remove(name); });
}

void PrinterSettings::printTestPage(const QString &name)
{
    // Le PDF est fait ici (polices, QPainter), puis envoyé hors de l'interface
    auto dir = std::make_shared<QTemporaryDir>();
    const QString file = dir->filePath(u"nashi-page-de-test.pdf"_s);
    if (!dir->isValid() || !writeTestPage(file, name)) {
        emit failed(tr("Impossible de préparer la page de test."));
        return;
    }
    auto backend = m_backend;
    action(u"testPage"_s, [backend, name, file, dir] {
        return backend->printFile(name, file, tr("Page de test Nashi"));
    }, tr("Page de test envoyée à %1.").arg(name));
}

void PrinterSettings::discover()
{
    if (m_discovering)
        return;
    m_discovering = true;
    m_devices.clear();
    emit devicesChanged();

    auto backend = m_backend;
    inBackground<QList<PrinterBackend::Device>>([backend] { return backend->discover(8); },
                                                [this](QList<PrinterBackend::Device> found) {
        QVariantList devices;
        QStringList seen;
        for (const auto &device : found) {
            // « ipp », « socket »… : types de connexion, pas des appareils
            if (!device.uri.contains(u"://"_s) || seen.contains(device.uri))
                continue;
            seen.append(device.uri);
            const QString label = !device.info.isEmpty() && device.info != u"Unknown"_s ? device.info
                : !device.makeModel.isEmpty() && device.makeModel != u"Unknown"_s ? device.makeModel : device.uri;
            const bool added = std::any_of(m_printers.cbegin(), m_printers.cend(), [&device](const QVariant &printer) {
                return printer.toMap().value(u"uri"_s).toString() == device.uri;
            });
            devices.append(QVariantMap {
                { u"uri"_s, device.uri },
                { u"label"_s, label },
                { u"makeModel"_s, device.makeModel },
                { u"network"_s, device.deviceClass == u"network"_s },
                { u"added"_s, added },
                { u"name"_s, suggestName(label) },
            });
        }
        m_devices = devices;
        m_discovering = false;
        emit devicesChanged();
    });
}

void PrinterSettings::add(const QString &name, const QString &uri, const QString &info, const QString &location)
{
    const QString problem = checkName(name);
    if (!problem.isEmpty()) {
        emit failed(problem);
        return;
    }
    const QString target = normalizeUri(uri);
    if (target.isEmpty()) {
        emit failed(tr("Adresse d’imprimante non valide."));
        return;
    }
    auto backend = m_backend;
    action(u"add"_s, [backend, name, target, info, location] {
        return backend->add(name, target, info.trimmed(), location.trimmed());
    }, tr("%1 est prête.").arg(info.trimmed().isEmpty() ? name : info.trimmed()));
}

QString PrinterSettings::suggestName(const QString &text) const
{
    // CUPS refuse espaces, « / », « # » et guillemets dans un nom de file
    QString base = text.normalized(QString::NormalizationForm_D);
    base.remove(QRegularExpression(u"[\\x{0300}-\\x{036f}]"_s));
    base.replace(QRegularExpression(u"[^A-Za-z0-9_-]+"_s), u"_"_s);
    base.replace(QRegularExpression(u"^_+|_+$"_s), QString());
    base = base.left(60);
    if (base.isEmpty())
        base = u"Imprimante"_s;

    const auto taken = [this](const QString &name) {
        return std::any_of(m_printers.cbegin(), m_printers.cend(), [&name](const QVariant &printer) {
            return printer.toMap().value(u"id"_s).toString().compare(name, Qt::CaseInsensitive) == 0;
        });
    };
    QString name = base;
    for (int n = 2; taken(name); ++n)
        name = base + u'_' + QString::number(n);
    return name;
}

QString PrinterSettings::checkName(const QString &name) const
{
    if (name.isEmpty())
        return tr("Choisissez un nom.");
    static const QRegularExpression allowed(u"^[A-Za-z0-9_-]{1,127}$"_s);
    if (!allowed.match(name).hasMatch())
        return tr("Lettres sans accent, chiffres, « - » et « _ » seulement.");
    const bool taken = std::any_of(m_printers.cbegin(), m_printers.cend(), [&name](const QVariant &printer) {
        return printer.toMap().value(u"id"_s).toString().compare(name, Qt::CaseInsensitive) == 0;
    });
    return taken ? tr("Une imprimante porte déjà ce nom.") : QString();
}

QString PrinterSettings::normalizeUri(const QString &address)
{
    const QString value = address.trimmed();
    if (value.isEmpty() || value.contains(QRegularExpression(u"\\s"_s)))
        return {};
    if (value.contains(u"://"_s))
        return value;
    // Une adresse seule : chemin IPP Everywhere habituel
    static const QRegularExpression host(u"^[A-Za-z0-9._:\\[\\]-]+$"_s);
    if (!host.match(value).hasMatch())
        return {};
    return u"ipp://"_s + value + u"/ipp/print"_s;
}
