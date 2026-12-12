#include "devicecapabilities.h"

#include <QLocale>

#include <algorithm>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

QVariantMap row(const QString &glyph, const QString &title, const QString &subtitle,
                const QString &kind, const QString &value = {})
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

ActionResult describe(const QVariantList &rows)
{
    QStringList lines;
    for (const QVariant &entry : rows) {
        const QVariantMap map = entry.toMap();
        lines.append(map.value(u"title"_s).toString() + u" — "_s + map.value(u"subtitle"_s).toString());
    }
    return { lines.join(u'\n') };
}

QString size(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeSIFormat);
}

bool isRemovable(const QVariantMap &drive)
{
    const QString bus = drive.value(u"bus"_s).toString();
    return !drive.value(u"system"_s).toBool() && drive.value(u"mediaAvailable"_s).toBool()
        && drive.value(u"kind"_s).toString() != "loop"_L1
        && (drive.value(u"removable"_s).toBool() || bus == "usb"_L1 || bus == "sdio"_L1);
}

}

DeviceCapabilities::DeviceCapabilities(const Sources &sources)
    : m_sources(sources)
{
}

void DeviceCapabilities::registerIn(NashiCore &core)
{
    Capability disks;
    disks.id = u"desktop.disks"_s;
    disks.title = tr("Disques et clés USB");
    disks.kinds = { u"disks"_s, u"disk.eject"_s };
    // Une demande mal tapée n'éjecte rien sans un oui
    disks.sensitiveWhenCorrected = { u"disk.eject"_s };
    disks.question = [](const Intent &) { return tr("Éjecter la clé ? (oui / non)"); };
    disks.run = [this](const Intent &intent) {
        return intent.kind == "disk.eject"_L1 ? runEject(intent) : describe(answerDisks());
    };
    disks.answer = [this](const Intent &intent) {
        return intent.kind == "disks"_L1 ? answerDisks() : QVariantList();
    };
    disks.prepare = [this](const Intent &) {
        if (m_sources.refreshDrives)
            m_sources.refreshDrives();
    };
    core.add(disks);

    Capability torrents;
    torrents.id = u"desktop.torrents"_s;
    torrents.title = tr("Téléchargements de Torrent");
    torrents.kinds = { u"torrents"_s, u"torrents."_s };
    torrents.run = [this](const Intent &intent) {
        if (intent.kind == "torrents"_L1)
            return describe(answerTorrents());
        return runPause(intent.kind == "torrents.pause"_L1);
    };
    torrents.answer = [this](const Intent &intent) {
        return intent.kind == "torrents"_L1 ? answerTorrents() : QVariantList();
    };
    core.add(torrents);
}

QVariantList DeviceCapabilities::removable() const
{
    QVariantList result;
    const QVariantList drives = m_sources.drives();
    for (const QVariant &entry : drives) {
        const QVariantMap drive = entry.toMap();
        if (!isRemovable(drive))
            continue;
        QString label;
        qint64 free = 0;
        qint64 total = 0;
        const QVariantList volumes = drive.value(u"volumes"_s).toList();
        for (const QVariant &item : volumes) {
            const QVariantMap volume = item.toMap();
            if (label.isEmpty())
                label = volume.value(u"label"_s).toString();
            const qint64 capacity = volume.value(u"total"_s, -1).toLongLong();
            if (capacity > 0) {
                total += capacity;
                free += capacity - volume.value(u"used"_s).toLongLong();
            }
        }
        const bool eject = drive.value(u"ejectable"_s).toBool()
            && (drive.value(u"removable"_s).toBool() || !drive.value(u"canPowerOff"_s).toBool());
        result.append(QVariantMap {
            { u"path"_s, drive.value(u"path"_s) },
            { u"name"_s, label.isEmpty() ? drive.value(u"name"_s).toString() : label },
            { u"model"_s, drive.value(u"name"_s) },
            { u"powerOff"_s, !eject },
            { u"free"_s, free },
            { u"total"_s, total },
            { u"size"_s, drive.value(u"size"_s) },
        });
    }
    return result;
}

// « value » : le chemin d'un support (ligne choisie), une partie de son nom,
// ou rien
QVariantList DeviceCapabilities::removableNamed(const QString &value) const
{
    const QString wanted = value.simplified();
    QVariantList result;
    const QVariantList all = removable();
    for (const QVariant &entry : all) {
        const QVariantMap drive = entry.toMap();
        if (wanted.isEmpty() || drive.value(u"path"_s).toString() == wanted
            || drive.value(u"name"_s).toString().contains(wanted, Qt::CaseInsensitive)
            || drive.value(u"model"_s).toString().contains(wanted, Qt::CaseInsensitive))
            result.append(entry);
    }
    return result;
}

QVariantList DeviceCapabilities::answerDisks() const
{
    const QString open = u"app.id"_s;
    const QString app = u"org.nashi.Disks"_s;
    QVariantList rows;
    // La place d'abord : Entrée ouvre Disques, jamais une éjection
    const QVariantList drives = m_sources.drives();
    for (const QVariant &entry : drives) {
        const QVariantMap drive = entry.toMap();
        if (isRemovable(drive) || drive.value(u"kind"_s).toString() == "loop"_L1)
            continue;
        const QVariantList volumes = drive.value(u"volumes"_s).toList();
        for (const QVariant &item : volumes) {
            const QVariantMap volume = item.toMap();
            const QString mount = volume.value(u"mountPoint"_s).toString();
            const qint64 total = volume.value(u"total"_s, -1).toLongLong();
            // Les partitions de démarrage n'intéressent personne
            if (total <= 0 || volume.value(u"hidden"_s).toBool() || mount.startsWith("/boot"_L1)
                || mount == "/efi"_L1 || rows.size() >= 4)
                continue;
            const QString label = volume.value(u"label"_s).toString();
            rows.append(row(u"app-disks"_s,
                tr("%1 libres sur %2").arg(size(total - volume.value(u"used"_s).toLongLong()), size(total)),
                mount == "/"_L1 ? tr("Système") : mount == "/home"_L1 ? tr("Dossier personnel")
                    : label.isEmpty() ? mount : label,
                open, app));
        }
    }
    const QVariantList keys = removable();
    for (const QVariant &entry : keys) {
        const QVariantMap key = entry.toMap();
        const qint64 total = key.value(u"total"_s).toLongLong();
        rows.append(row(u"app-usb"_s, tr("Éjecter « %1 »").arg(key.value(u"name"_s).toString()),
            total > 0 ? tr("%1 libres sur %2").arg(size(key.value(u"free"_s).toLongLong()), size(total))
                      : size(key.value(u"size"_s).toLongLong()),
            u"disk.eject"_s, key.value(u"path"_s).toString()));
    }
    if (rows.isEmpty())
        rows.append(row(u"app-disks"_s, tr("Aucun disque à montrer"), tr("Disques"), open, app));
    return rows;
}

ActionResult DeviceCapabilities::runEject(const Intent &intent)
{
    const QVariantList found = removableNamed(intent.value);
    if (found.isEmpty())
        return failure(intent.value.isEmpty() ? tr("Il n’y a aucune clé à éjecter.")
                                              : tr("Je ne vois pas « %1 ».").arg(intent.value));
    if (found.size() > 1) {
        ActionResult result { tr("Laquelle ?") };
        result.choiceKind = u"disk.eject"_s;
        for (const QVariant &entry : found) {
            const QVariantMap key = entry.toMap();
            result.choices.append({ key.value(u"path"_s).toString(), key.value(u"name"_s).toString() });
        }
        return result;
    }
    const QVariantMap key = found.first().toMap();
    m_sources.eject(key.value(u"path"_s).toString(), key.value(u"powerOff"_s).toBool());
    // La suite (« tu peux retirer ») arrive en notification
    return { tr("J’éjecte « %1 », attends mon signal.").arg(key.value(u"name"_s).toString()) };
}

QVariantList DeviceCapabilities::answerTorrents() const
{
    const QString open = u"app.id"_s;
    const QString app = u"org.nashi.Torrent"_s;
    const std::optional<QVariantList> transfers = m_sources.transfers();
    if (!transfers)
        return { row(u"app-torrent"_s, tr("Torrent n’est pas ouvert"), tr("Rien ne se télécharge"), open, app) };
    if (transfers->isEmpty())
        return { row(u"app-torrent"_s, tr("Aucun transfert"), tr("Torrent"), open, app) };

    QVariantList rows;
    bool running = false;
    bool paused = false;
    for (const QVariant &entry : *transfers) {
        const QVariantMap transfer = entry.toMap();
        const QString state = transfer.value(u"state"_s).toString();
        running = running || state == "downloading"_L1 || state == "seeding"_L1
            || state == "metadata"_L1 || state == "checking"_L1;
        paused = paused || state == "paused"_L1;
        if (rows.size() >= 5)
            continue;
        const QString percent = tr("%1 %").arg(int(transfer.value(u"progress"_s).toDouble() * 100));
        const QString detail = state == "downloading"_L1
                ? percent + u" · "_s + tr("%1/s").arg(size(transfer.value(u"rate"_s).toLongLong()))
            : state == "paused"_L1 ? tr("En pause · %1").arg(percent)
            : state == "seeding"_L1 || state == "done"_L1 ? tr("Terminé")
            : state == "error"_L1 ? tr("Erreur")
            : tr("Préparation…");
        rows.append(row(u"app-torrent"_s, transfer.value(u"name"_s).toString(), detail, open, app));
    }
    if (running)
        rows.append(row(u"action-run"_s, tr("Tout mettre en pause"), tr("Torrent"), u"torrents.pause"_s));
    if (paused)
        rows.append(row(u"action-run"_s, tr("Tout reprendre"), tr("Torrent"), u"torrents.resume"_s));
    return rows;
}

ActionResult DeviceCapabilities::runPause(bool paused)
{
    const std::optional<QVariantList> transfers = m_sources.transfers();
    if (!transfers)
        return failure(tr("Torrent n’est pas ouvert."));
    if (transfers->isEmpty())
        return failure(tr("Il n’y a aucun transfert."));
    m_sources.pauseTransfers(paused);
    return { paused ? tr("Téléchargements en pause.") : tr("Téléchargements relancés.") };
}
