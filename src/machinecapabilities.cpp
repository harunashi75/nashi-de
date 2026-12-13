#include "machinecapabilities.h"

#include "controls/busyprocess.h"
#include "core/controls.h"
#include "resourcemonitor.h"

#include <QLocale>

#include <algorithm>

using namespace Qt::StringLiterals;
using namespace Core;
using namespace Core::Controls;

namespace {

// Les contrôles de la machine, et le mot qui les nomme
constexpr auto Machine = "machine";
constexpr auto Processor = "processeur";
constexpr auto Memory = "mémoire";
constexpr auto Gpu = "gpu";
constexpr auto Disks = "disques";
constexpr auto Network = "débit";
constexpr auto Programs = "programmes";

// Une ligne à lire : rien ne se passe au clic
QVariantMap value(const QString &title, const QString &text)
{
    return item(title, text);
}

// Une ligne qui ouvre un autre contrôle (EphemeralWindow.runItem)
QVariantMap opens(const QString &title, const QString &text, const QString &control)
{
    return item(title, text, u"control"_s, control);
}

ActionResult failure(const QString &message)
{
    ActionResult result { message };
    result.failed = true;
    return result;
}

QString percent(double value)
{
    return MachineCapabilities::tr("%1 %").arg(qRound(value));
}

// Ethernet ou Wi-Fi ; pas les ponts des machines virtuelles ni les tunnels
bool isReal(const QVariantMap &link)
{
    const QString type = link.value(u"type"_s).toString();
    return type == "Ethernet"_L1 || type == "Wi-Fi"_L1;
}

QString degrees(double value)
{
    return MachineCapabilities::tr("%1 °C").arg(qRound(value));
}

}

MachineCapabilities::MachineCapabilities(const Sources &sources)
    : m_sources(sources)
{
    m_measuring.setSingleShot(true);
    m_measuring.setInterval(20000);
    QObject::connect(&m_measuring, &QTimer::timeout, m_sources.busy, [this] {
        m_sources.busy->setActive(false);
        m_sources.resources->setActive(false);
    });
}

void MachineCapabilities::registerIn(NashiCore &core)
{
    m_core = &core;

    // « cpu », « lent », « la machine » : l'ensemble
    Capability system;
    system.id = u"desktop.system"_s;
    system.title = tr("Système");
    system.kinds = { u"system"_s };
    system.answer = [this](const Intent &) { return m_core->answers(u"control"_s, QString::fromUtf8(Machine)); };
    // Demandé à Airi : le contrôle apparaît, et elle le dit
    system.run = [this](const Intent &) { return m_core->execute({ u"control"_s, QString::fromUtf8(Machine) }, true); };
    system.controls = {
        { QString::fromUtf8(Machine), tr("La machine"), {} },
        { QString::fromUtf8(Processor), tr("Processeur"), {} },
        { QString::fromUtf8(Memory), tr("Mémoire"), {} },
        { QString::fromUtf8(Gpu), tr("GPU"), {} },
        { QString::fromUtf8(Disks), tr("Disques"), {} },
        { QString::fromUtf8(Network), tr("Débit"), {} },
        { QString::fromUtf8(Programs), tr("Programmes"), { u"process.terminate"_s } },
    };
    system.control = [this](const QString &name) { return parts(name); };
    // Mesurer seulement le temps qu'un de ces contrôles est montré
    system.prepare = [this](const Intent &intent) {
        if (intent.kind == "control"_L1)
            measure();
    };
    core.add(system);
    core.watch(m_sources.resources, &ResourceMonitor::updated);

    // Arrêter un programme demande toujours un oui. Sans valeur : le
    // processus le plus gourmand ; « g:nom » : tous ceux d'un programme
    Capability process;
    process.id = u"desktop.process"_s;
    process.title = tr("Processus");
    process.kinds = { u"process.terminate"_s };
    process.sensitive = { u"process.terminate"_s };
    process.question = [this](const Intent &intent) {
        const QString name = intent.value.startsWith("g:"_L1) ? intent.value.mid(2) : m_sources.busy->name();
        return name.isEmpty() ? tr("Terminer ce processus ? (oui / non)") : tr("Arrêter %1 ? (oui / non)").arg(name);
    };
    process.run = [this](const Intent &intent) {
        if (intent.value.isEmpty())
            return m_sources.busy->terminate() ? ActionResult { tr("Processus terminé.") }
                                               : failure(tr("Je ne peux pas terminer ce processus."));
        const QString name = intent.value.mid(2);
        return m_sources.busy->terminate(intent.value) ? ActionResult { tr("J’ai demandé à %1 de s’arrêter.").arg(name) }
                                                       : failure(tr("Je ne peux pas arrêter %1.").arg(name));
    };
    core.add(process);
    core.watch(m_sources.busy, &BusyProcess::changed);
}

void MachineCapabilities::measure()
{
    m_sources.busy->setActive(true);
    if (!m_sources.resources->active()) {
        m_sources.resources->setInterval(1000);
        m_sources.resources->setActive(true);
        m_sources.resources->refresh();
    }
    m_measuring.start();
}

QVariantList MachineCapabilities::parts(const QString &name) const
{
    if (name == QString::fromUtf8(Machine))
        return overview();
    if (name == QString::fromUtf8(Processor))
        return processor();
    if (name == QString::fromUtf8(Memory))
        return memory();
    if (name == QString::fromUtf8(Gpu))
        return gpus();
    if (name == QString::fromUtf8(Disks))
        return disks();
    if (name == QString::fromUtf8(Network))
        return network();
    if (name == QString::fromUtf8(Programs))
        return programs();
    return {};
}

QString MachineCapabilities::size(double bytes)
{
    const QLocale locale;
    const double kilo = 1024, mega = kilo * 1024, giga = mega * 1024;
    if (bytes >= giga)
        return tr("%1 Go").arg(locale.toString(bytes / giga, 'f', bytes >= 100 * giga ? 0 : 1));
    if (bytes >= mega)
        return tr("%1 Mo").arg(qRound(bytes / mega));
    return tr("%1 ko").arg(qRound(bytes / kilo));
}

QString MachineCapabilities::portion(double used, double total)
{
    const QLocale locale;
    const double mega = 1024.0 * 1024, giga = mega * 1024;
    if (total >= giga)
        return tr("%1 sur %2 Go").arg(locale.toString(used / giga, 'f', 1),
                                      locale.toString(total / giga, 'f', total >= 10 * giga ? 0 : 1));
    if (total >= mega)
        return tr("%1 sur %2 Mo").arg(qRound(used / mega)).arg(qRound(total / mega));
    return tr("%1 sur %2").arg(size(used), size(total));
}

QString MachineCapabilities::rate(double bytesPerSecond)
{
    return tr("%1/s").arg(size(bytesPerSecond));
}

QVariantMap MachineCapabilities::resource(const QString &kind) const
{
    const QVariantList found = resources(kind);
    return found.isEmpty() ? QVariantMap {} : found.first().toMap();
}

QVariantList MachineCapabilities::resources(const QString &kind) const
{
    QVariantList found;
    for (const QVariant &entry : m_sources.resources->resources()) {
        if (entry.toMap().value(u"kind"_s).toString() == kind)
            found.append(entry);
    }
    return found;
}

// ------------------------------------------------------------ l'ensemble

QVariantList MachineCapabilities::overview() const
{
    const BusyProcess &busy = *m_sources.busy;
    const QVariantMap cpu = resource(u"cpu"_s);
    if (cpu.isEmpty())
        return { info(u"state"_s, tr("La machine"), tr("je mesure…")) };

    // Un mot pour l'ensemble, puis une ligne par ressource : chacune ouvre
    // son détail. « ferme » arrête le plus gourmand, après un oui
    const double usage = cpu.value(u"value"_s).toDouble();
    const QString mood = usage < 25 ? tr("calme") : usage < 70 ? tr("occupée") : tr("à fond");
    QVariantList actions;
    if (!busy.name().isEmpty() && busy.canTerminate())
        actions.append(action(tr("ferme %1").arg(busy.name()), u"process.terminate"_s));
    QVariantList parts { info(u"state"_s, tr("La machine"), mood, actions) };

    QVariantList rows;
    rows.append(opens(tr("processeur"), percent(usage), QString::fromUtf8(Processor)));
    const QVariantMap memory = resource(u"memory"_s);
    if (!memory.isEmpty())
        rows.append(opens(tr("mémoire"), portion(memory.value(u"used"_s).toDouble(), memory.value(u"total"_s).toDouble()),
                          QString::fromUtf8(Memory)));
    for (const QVariant &entry : resources(u"gpu"_s)) {
        const QVariantMap gpu = entry.toMap();
        rows.append(opens(gpu.value(u"title"_s).toString(), percent(gpu.value(u"value"_s).toDouble()), QString::fromUtf8(Gpu)));
    }

    double read = 0, written = 0;
    for (const QVariant &entry : resources(u"disk"_s)) {
        read += entry.toMap().value(u"readRate"_s).toDouble();
        written += entry.toMap().value(u"writeRate"_s).toDouble();
    }
    if (!resources(u"disk"_s).isEmpty())
        rows.append(opens(tr("disques"), read + written < 1024 ? tr("au repos")
                              : tr("lecture %1 · écriture %2").arg(rate(read), rate(written)),
                          QString::fromUtf8(Disks)));

    double received = 0, sent = 0;
    bool connected = false;
    for (const QVariant &entry : resources(u"network"_s)) {
        const QVariantMap link = entry.toMap();
        if (!isReal(link))
            continue;
        connected = true;
        received += link.value(u"receiveRate"_s).toDouble();
        sent += link.value(u"sendRate"_s).toDouble();
    }
    if (connected)
        rows.append(opens(tr("réseau"), received + sent < 1024 ? tr("au repos")
                              : tr("↓ %1 · ↑ %2").arg(rate(received), rate(sent)),
                          QString::fromUtf8(Network)));

    if (!busy.name().isEmpty())
        rows.append(opens(tr("le plus gourmand"), tr("%1 · %2 %").arg(busy.name()).arg(qRound(busy.cpu())),
                          QString::fromUtf8(Programs)));

    // La température du processeur, sinon celle du GPU
    double temperature = cpu.value(u"temperature"_s).toDouble();
    if (temperature <= 0)
        temperature = resource(u"gpu"_s).value(u"temperature"_s).toDouble();
    if (temperature > 0)
        rows.append(opens(tr("température"), degrees(temperature), QString::fromUtf8(Processor)));

    parts.append(list(u"details"_s, {}, rows));
    return parts;
}

// ------------------------------------------------------------ les détails

QVariantList MachineCapabilities::processor() const
{
    const QVariantMap cpu = resource(u"cpu"_s);
    if (cpu.isEmpty())
        return { info(u"cpu"_s, tr("Processeur"), tr("je mesure…")) };
    const QLocale locale;

    QVariantList rows;
    const QString model = cpu.value(u"name"_s).toString();
    if (!model.isEmpty())
        rows.append(value(tr("modèle"), model));
    const int cores = cpu.value(u"cores"_s).toInt();
    const int threads = cpu.value(u"threads"_s).toInt();
    if (cores > 0)
        rows.append(value(tr("cœurs"), threads > cores ? tr("%1 cœurs, %2 fils").arg(cores).arg(threads)
                                                       : tr("%1 cœurs").arg(cores)));
    const double frequency = cpu.value(u"frequency"_s).toDouble();
    if (frequency > 0)
        rows.append(value(tr("fréquence"), tr("%1 GHz").arg(locale.toString(frequency / 1000, 'f', 2))));
    const double temperature = cpu.value(u"temperature"_s).toDouble();
    if (temperature > 0)
        rows.append(value(tr("température"), degrees(temperature)));
    const QVariantList load = cpu.value(u"load"_s).toList();
    if (load.size() == 3)
        rows.append(value(tr("charge (1, 5, 15 min)"), u"%1 · %2 · %3"_s.arg(locale.toString(load.at(0).toDouble(), 'f', 2),
                                                                               locale.toString(load.at(1).toDouble(), 'f', 2),
                                                                               locale.toString(load.at(2).toDouble(), 'f', 2))));
    const int processes = cpu.value(u"processes"_s).toInt();
    if (processes > 0)
        rows.append(value(tr("processus"), locale.toString(processes)));
    const qint64 uptime = qint64(cpu.value(u"uptime"_s).toDouble());
    if (uptime > 0) {
        const qint64 days = uptime / 86400, hours = uptime % 86400 / 3600, minutes = uptime % 3600 / 60;
        rows.append(value(tr("allumée depuis"), days > 0 ? tr("%1 j %2 h").arg(days).arg(hours)
                                                          : tr("%1 h %2").arg(hours).arg(minutes, 2, 10, u'0')));
    }

    return { info(u"cpu"_s, tr("Processeur"), percent(cpu.value(u"value"_s).toDouble())), list(u"details"_s, {}, rows) };
}

QVariantList MachineCapabilities::memory() const
{
    const QVariantMap memory = resource(u"memory"_s);
    if (memory.isEmpty())
        return { info(u"memory"_s, tr("Mémoire"), tr("je mesure…")) };

    QVariantList rows {
        value(tr("utilisée"), size(memory.value(u"used"_s).toDouble())),
        value(tr("disponible"), size(memory.value(u"available"_s).toDouble())),
        value(tr("en cache"), size(memory.value(u"cached"_s).toDouble())),
    };
    const double swapTotal = memory.value(u"swapTotal"_s).toDouble();
    if (swapTotal > 0)
        rows.append(value(tr("échange"), portion(memory.value(u"swapUsed"_s).toDouble(), swapTotal)));

    return { info(u"memory"_s, tr("Mémoire"), portion(memory.value(u"used"_s).toDouble(), memory.value(u"total"_s).toDouble())),
             list(u"details"_s, {}, rows) };
}

QVariantList MachineCapabilities::gpus() const
{
    const QVariantList found = resources(u"gpu"_s);
    if (found.isEmpty()) {
        // Sans gpu_busy_percent (NVIDIA, la plupart des Intel), rien à lire
        return { info(u"gpu"_s, tr("GPU"), m_sources.resources->resources().isEmpty() ? tr("je mesure…") : tr("non mesurable"),
                      {}, tr("Son pilote ne publie pas son activité.")) };
    }

    QVariantList parts;
    const QLocale locale;
    for (const QVariant &entry : found) {
        const QVariantMap gpu = entry.toMap();
        QVariantList rows;
        const QString name = gpu.value(u"name"_s).toString();
        if (!name.isEmpty())
            rows.append(value(tr("carte"), name));
        const double vramTotal = gpu.value(u"vramTotal"_s).toDouble();
        if (vramTotal > 0)
            rows.append(value(tr("mémoire vidéo"), portion(gpu.value(u"vramUsed"_s).toDouble(), vramTotal)));
        const double temperature = gpu.value(u"temperature"_s).toDouble();
        if (temperature > 0)
            rows.append(value(tr("température"), degrees(temperature)));
        const double power = gpu.value(u"power"_s).toDouble();
        if (power > 0)
            rows.append(value(tr("consommation"), tr("%1 W").arg(qRound(power))));
        const double fan = gpu.value(u"fan"_s).toDouble();
        if (fan > 0)
            rows.append(value(tr("ventilateur"), tr("%1 tr/min").arg(locale.toString(qRound(fan)))));
        const double clock = gpu.value(u"coreClock"_s).toDouble();
        if (clock > 0)
            rows.append(value(tr("fréquence"), tr("%1 MHz").arg(locale.toString(qRound(clock)))));
        parts.append(info(gpu.value(u"id"_s).toString(), gpu.value(u"title"_s).toString(), percent(gpu.value(u"value"_s).toDouble())));
        parts.append(list(gpu.value(u"id"_s).toString() + u":details"_s, {}, rows));
    }
    return parts;
}

QVariantList MachineCapabilities::disks() const
{
    const QVariantList found = resources(u"disk"_s);
    if (found.isEmpty())
        return { info(u"disks"_s, tr("Disques"), tr("je mesure…")) };

    // L'activité du plus occupé en grand, puis une ligne par disque
    double busiest = 0;
    QVariantList rows;
    for (const QVariant &entry : found) {
        const QVariantMap disk = entry.toMap();
        busiest = std::max(busiest, disk.value(u"value"_s).toDouble());
        const double read = disk.value(u"readRate"_s).toDouble();
        const double written = disk.value(u"writeRate"_s).toDouble();
        QString title = disk.value(u"name"_s).toString();
        if (disk.value(u"system"_s).toBool())
            title = tr("%1 · système").arg(title);
        QString text = read + written < 1024 ? tr("au repos")
            : read < 1024 ? tr("écrit %1").arg(rate(written))
            : written < 1024 ? tr("lit %1").arg(rate(read))
            : tr("lit %1 · écrit %2").arg(rate(read), rate(written));
        const double used = disk.value(u"used"_s).toDouble();
        const double total = disk.value(u"mountedTotal"_s).toDouble();
        if (total > 0)
            text = tr("%1 · %2 libres").arg(text, size(std::max(0.0, total - used)));
        rows.append(value(title, text));
    }
    return { info(u"disks"_s, tr("Disques"), busiest < 1 ? tr("au repos") : tr("%1 % occupés").arg(qRound(busiest))),
             list(u"details"_s, {}, rows, tr("« disques » dans la ligne les liste, pour éjecter une clé.")) };
}

QVariantList MachineCapabilities::network() const
{
    // Les interfaces réelles (Ethernet, Wi-Fi), pas les ponts des machines virtuelles
    double received = 0, sent = 0;
    QVariantList rows;
    QString address;
    for (const QVariant &entry : resources(u"network"_s)) {
        const QVariantMap link = entry.toMap();
        if (!isReal(link))
            continue;
        const double in = link.value(u"receiveRate"_s).toDouble();
        const double out = link.value(u"sendRate"_s).toDouble();
        received += in;
        sent += out;
        const bool up = link.value(u"state"_s).toString() == "up"_L1;
        rows.append(value(link.value(u"title"_s).toString(),
                          !up ? tr("déconnecté") : in + out < 1024 ? tr("au repos")
                                                 : tr("↓ %1 · ↑ %2").arg(rate(in), rate(out))));
        if (up && address.isEmpty())
            address = link.value(u"ipv4"_s).toString().section(u", "_s, 0, 0);
    }
    if (rows.isEmpty())
        return { info(u"network"_s, tr("Débit"), m_sources.resources->resources().isEmpty() ? tr("je mesure…") : tr("aucune connexion")) };

    return { info(u"network"_s, tr("Débit"), received + sent < 1024 ? tr("au repos") : tr("↓ %1 · ↑ %2").arg(rate(received), rate(sent)),
                  {}, address.isEmpty() ? QString() : tr("Adresse : %1").arg(address)),
             list(u"details"_s, {}, rows) };
}

QVariantList MachineCapabilities::programs() const
{
    const QVariantList found = m_sources.busy->programs(8);
    if (found.isEmpty())
        return { info(u"programs"_s, tr("Programmes"), tr("je mesure…")) };

    // Ce qui pèse le plus en premier ; un clic l'arrête, après un oui
    QVariantList rows;
    for (const QVariant &entry : found) {
        const QVariantMap program = entry.toMap();
        const int count = program.value(u"count"_s).toInt();
        const QString name = program.value(u"name"_s).toString();
        const QString title = count > 1 ? tr("%1 ×%2").arg(name).arg(count) : name;
        const QString text = tr("%1 · %2").arg(percent(program.value(u"cpu"_s).toDouble()),
                                               size(program.value(u"memory"_s).toDouble()));
        if (program.value(u"protected"_s).toBool())
            rows.append(value(title, text));
        else
            rows.append(item(title, text, u"process.terminate"_s, program.value(u"key"_s).toString()));
    }
    return { list(u"programs"_s, tr("Programmes"), rows, tr("Un clic arrête le programme, après confirmation.")) };
}
