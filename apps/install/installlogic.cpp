#include "installlogic.h"

#include "collation.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QHash>
#include <QRegularExpression>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace InstallLogic {

namespace {

// Une partition (ou le disque lui-même) est-elle montée ?
bool mounted(const QJsonObject &device)
{
    const QJsonArray points = device.value(u"mountpoints"_s).toArray();
    return std::any_of(points.begin(), points.end(), [](const QJsonValue &point) {
        return !point.toString().isEmpty();
    });
}

template<typename Test>
bool anyChild(const QJsonObject &device, const Test &test)
{
    if (test(device))
        return true;
    const QJsonArray children = device.value(u"children"_s).toArray();
    return std::any_of(children.begin(), children.end(), [&](const QJsonValue &child) {
        return anyChild(child.toObject(), test);
    });
}

// lsblk -b donne les tailles en nombre (ou en texte selon la version)
qint64 sizeOf(const QJsonObject &device)
{
    const QJsonValue size = device.value(u"size"_s);
    return size.isString() ? size.toString().toLongLong() : qint64(size.toDouble());
}

bool flag(const QJsonValue &value)
{
    return value.isBool() ? value.toBool() : value.toString() == u"1";
}

void sortByLabel(QVariantList &choices)
{
    QCollator collator = Nashi::collator();
    std::stable_sort(choices.begin(), choices.end(), [&collator](const QVariant &a, const QVariant &b) {
        return collator.compare(a.toMap().value(u"label"_s).toString(),
                                b.toMap().value(u"label"_s).toString()) < 0;
    });
}

// Les langues traduites en tête : la variante principale de chacune, puis
// les autres ; le reste du monde ensuite
int localeRank(const QString &id)
{
    if (id == u"fr_FR.UTF-8")
        return 0;
    if (id == u"en_US.UTF-8")
        return 1;
    if (id.startsWith(u"fr_"))
        return 2;
    if (id.startsWith(u"en_"))
        return 3;
    return 4;
}

}

QVariantList parseDisks(const QByteArray &lsblkJson, const QString &liveSource)
{
    QVariantList disks;
    const QJsonArray devices = QJsonDocument::fromJson(lsblkJson).object()
        .value(u"blockdevices"_s).toArray();
    for (const QJsonValue &value : devices) {
        const QJsonObject device = value.toObject();
        const QString path = device.value(u"path"_s).toString();
        if (device.value(u"type"_s).toString() != u"disk" || path.isEmpty()
            || path.startsWith(u"/dev/zram"_s))
            continue;

        const qint64 size = sizeOf(device);
        const bool gpt = device.value(u"pttype"_s).toString() == u"gpt";
        QString esp;
        QVariantList partitions;
        QVariantList parts;   // toutes, EFI comprise, pour le dessin
        QList<std::pair<qint64, qint64>> extents;
        const QJsonArray children = device.value(u"children"_s).toArray();
        for (const QJsonValue &childValue : children) {
            const QJsonObject child = childValue.toObject();
            if (child.value(u"type"_s).toString() != u"part")
                continue;
            const qint64 partSize = sizeOf(child);
            const QJsonValue start = child.value(u"start"_s);
            const bool placed = !start.isNull() && !start.isUndefined();
            const qint64 sector = start.isString() ? start.toString().toLongLong() : qint64(start.toDouble());
            if (placed)
                extents.append({ sector, partSize });
            const bool isEsp = child.value(u"parttype"_s).toString().toLower() == QLatin1String(EspType);
            if (isEsp && esp.isEmpty())
                esp = child.value(u"path"_s).toString();
            const bool partMounted = anyChild(child, mounted);
            const bool partLive = !liveSource.isEmpty() && anyChild(child, [&](const QJsonObject &entry) {
                const QString kname = entry.value(u"kname"_s).toString();
                return entry.value(u"path"_s).toString() == liveSource
                    || (!kname.isEmpty() && u"/dev/"_s + kname == liveSource);
            });
            const QString fstype = child.value(u"fstype"_s).toString();
            const QString partType = child.value(u"parttype"_s).toString().toLower();
            // Une partition étendue (MBR) n'est que l'enveloppe des autres
            if (placed && partType != u"0x5" && partType != u"0xf") {
                parts.append(QVariantMap {
                    { u"kind"_s, u"part"_s },
                    { u"path"_s, child.value(u"path"_s).toString() },
                    { u"start"_s, sector * 512 },
                    { u"size"_s, partSize },
                    { u"fstype"_s, fstype },
                    { u"label"_s, child.value(u"label"_s).toString() },
                    { u"esp"_s, isEsp },
                    { u"homeUsable"_s, !isEsp && (fstype == u"ext4"_s || fstype == u"xfs"_s) },
                    { u"use"_s, QString() },
                    { u"format"_s, false },
                    { u"isNew"_s, false },
                });
            }
            if (isEsp)
                continue;
            partitions.append(QVariantMap {
                { u"path"_s, child.value(u"path"_s).toString() },
                { u"size"_s, partSize },
                { u"fstype"_s, child.value(u"fstype"_s).toString() },
                { u"label"_s, child.value(u"label"_s).toString() },
                { u"usable"_s, gpt && !partMounted && !partLive && partSize >= MinimumPlaceBytes },
                // Un /home d'avant, gardé tel quel (ext4 ou xfs, sans sous-volumes)
                { u"homeUsable"_s, !partMounted && !partLive
                    && (fstype == u"ext4"_s || fstype == u"xfs"_s) },
            });
        }
        const qint64 freeBytes = gpt ? largestFree(size, extents) : 0;
        // La clé live peut être une partition, le disque entier ou, avec
        // Ventoy, un périphérique virtuel (/dev/mapper/ventoy = /dev/dm-0)
        // posé sur la clé : comparer le chemin et le nom noyau
        const bool live = !liveSource.isEmpty() && anyChild(device, [&](const QJsonObject &entry) {
            const QString kname = entry.value(u"kname"_s).toString();
            return entry.value(u"path"_s).toString() == liveSource
                || (!kname.isEmpty() && u"/dev/"_s + kname == liveSource);
        });
        const bool inUse = anyChild(device, mounted);
        const bool tooSmall = size < MinimumDiskBytes;

        // Ni table, ni système de fichiers posé à même le disque
        const bool blank = device.value(u"pttype"_s).toString().isEmpty()
            && device.value(u"fstype"_s).toString().isEmpty() && children.isEmpty();

        disks.append(QVariantMap {
            { u"layout"_s, interleave(parts, size) },
            { u"manual"_s, gpt || blank },
            { u"path"_s, path },
            { u"model"_s, device.value(u"model"_s).toString().trimmed() },
            { u"size"_s, size },
            { u"transport"_s, device.value(u"tran"_s).toString() },
            { u"removable"_s, flag(device.value(u"rm"_s)) },
            { u"live"_s, live },
            { u"inUse"_s, inUse },
            { u"tooSmall"_s, tooSmall },
            { u"usable"_s, !live && !inUse && !tooSmall },
            { u"gpt"_s, gpt },
            { u"esp"_s, esp },
            { u"freeBytes"_s, freeBytes },
            { u"freeUsable"_s, !live && !inUse && freeBytes >= MinimumPlaceBytes },
            { u"partitions"_s, partitions },
        });
    }
    return disks;
}

qint64 largestFree(qint64 diskBytes, const QList<std::pair<qint64, qint64>> &partitions)
{
    constexpr qint64 Margin = 1024 * 1024;
    QList<std::pair<qint64, qint64>> sorted;
    for (const auto &[start, size] : partitions)
        sorted.append({ start * 512, start * 512 + size });
    std::sort(sorted.begin(), sorted.end());
    qint64 largest = 0;
    qint64 from = Margin;
    for (const auto &[begin, end] : std::as_const(sorted)) {
        largest = std::max(largest, begin - from);
        from = std::max(from, end);
    }
    largest = std::max(largest, diskBytes - Margin - from);
    return std::max<qint64>(0, largest);
}

namespace {

bool isFree(const QVariantMap &row)
{
    return row.value(u"kind"_s) == u"free"_s;
}

QVariantList partsOf(const QVariantList &rows)
{
    QVariantList parts;
    std::copy_if(rows.begin(), rows.end(), std::back_inserter(parts),
                 [](const QVariant &row) { return !isFree(row.toMap()); });
    return parts;
}

// La rangée qui tient cet usage, vide si aucune
QVariantMap holder(const QVariantList &rows, const QString &use)
{
    for (const QVariant &value : rows) {
        const QVariantMap row = value.toMap();
        if (row.value(u"use"_s).toString() == use)
            return row;
    }
    return {};
}

// Une partition EFI déjà là : le noyau ira sur une partition de démarrage
bool keepsEsp(const QVariantList &rows)
{
    const QVariantMap efi = holder(rows, u"efi"_s);
    return !efi.isEmpty() && !efi.value(u"isNew"_s).toBool();
}

QVariantMap planned(const QString &role, qint64 size, const QVariantMap &row = {})
{
    return { { u"role"_s, role }, { u"size"_s, size },
             { u"label"_s, row.value(u"label"_s).toString() },
             { u"fstype"_s, row.value(u"fstype"_s).toString() },
             { u"path"_s, row.value(u"path"_s).toString() },
             { u"esp"_s, row.value(u"esp"_s).toBool() },
             { u"format"_s, row.value(u"format"_s).toBool() } };
}

// Le plan, tel que nashi-install-run le lit
QHash<QString, QString> manualSettings(const QVariantList &layout, const QVariantList &rows)
{
    QStringList created, removed, formatted;
    QHash<QString, QString> settings;
    QSet<QString> kept;
    for (const QVariant &value : rows) {
        const QVariantMap row = value.toMap();
        if (isFree(row))
            continue;
        const QString path = row.value(u"path"_s).toString();
        const QString use = row.value(u"use"_s).toString();
        if (row.value(u"isNew"_s).toBool()) {
            const QString name = use == u"/" ? u"root"_s : use == u"/home" ? u"home"_s
                : use == u"efi" ? u"efi"_s : u"data"_s;
            created.append(u"%1:%2:%3"_s.arg(row.value(u"start"_s).toLongLong() / MiB)
                               .arg(row.value(u"size"_s).toLongLong() / MiB).arg(name));
            continue;
        }
        kept.insert(path);
        if (use == u"/") {
            settings[u"ROOT_PARTITION"_s] = path;
        } else if (use == u"efi") {
            settings[u"EFI_PARTITION"_s] = path;
        } else if (use == u"/home") {
            settings[u"HOME_PARTITION"_s] = path;
            settings[u"HOME_FORMAT"_s] = row.value(u"format"_s).toBool() ? u"1"_s : u"0"_s;
        } else if (row.value(u"format"_s).toBool()) {
            formatted.append(path);
        }
    }
    for (const QVariant &value : layout) {
        const QVariantMap row = value.toMap();
        if (!isFree(row) && !kept.contains(row.value(u"path"_s).toString()))
            removed.append(row.value(u"path"_s).toString());
    }
    settings[u"DELETE"_s] = removed.join(u' ');
    settings[u"FORMAT"_s] = formatted.join(u' ');
    settings[u"CREATE"_s] = created.join(u' ');
    return settings;
}

}

QVariantList interleave(const QVariantList &parts, qint64 diskBytes)
{
    QVariantList sorted = parts;
    std::stable_sort(sorted.begin(), sorted.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(u"start"_s).toLongLong() < b.toMap().value(u"start"_s).toLongLong();
    });
    QVariantList rows;
    // 1 Mio au début et à la fin : la table GPT et sa copie
    qint64 from = MiB;
    const auto addFree = [&rows, &from](qint64 to) {
        const qint64 begin = (from + MiB - 1) / MiB * MiB;
        const qint64 size = to / MiB * MiB - begin;
        if (size >= MinimumFreeBytes)
            rows.append(QVariantMap { { u"kind"_s, u"free"_s }, { u"start"_s, begin }, { u"size"_s, size } });
    };
    for (const QVariant &part : std::as_const(sorted)) {
        const qint64 start = part.toMap().value(u"start"_s).toLongLong();
        addFree(start);
        rows.append(part);
        from = std::max(from, start + part.toMap().value(u"size"_s).toLongLong());
    }
    addFree(diskBytes - MiB);
    return rows;
}

QVariantList manualCreate(const QVariantList &rows, int index, qint64 bytes, qint64 diskBytes)
{
    const QVariantMap space = rows.value(index).toMap();
    if (!isFree(space) || bytes <= 0)
        return rows;
    const qint64 room = space.value(u"size"_s).toLongLong();
    // Arrondi vers le haut : « 20 Go » demandés font 20 Go au moins
    qint64 size = std::max<qint64>((bytes + MiB - 1) / MiB * MiB, MiB);
    // Un reste trop petit pour servir va avec la partition
    if (room - size < MinimumFreeBytes)
        size = room;

    QString use;
    if (holder(rows, u"efi"_s).isEmpty() && size >= MinimumEfiBytes && size <= 4 * GiB)
        use = u"efi"_s;
    else if (holder(rows, u"/"_s).isEmpty() && size >= MinimumDiskBytes)
        use = u"/"_s;
    else if (holder(rows, u"/home"_s).isEmpty() && !holder(rows, u"/"_s).isEmpty())
        use = u"/home"_s;

    QVariantList parts = partsOf(rows);
    parts.append(QVariantMap {
        { u"kind"_s, u"part"_s }, { u"path"_s, QString() },
        { u"start"_s, space.value(u"start"_s).toLongLong() }, { u"size"_s, size },
        { u"fstype"_s, use == u"efi" ? u"vfat"_s : u"ext4"_s }, { u"label"_s, QString() },
        { u"esp"_s, false }, { u"homeUsable"_s, false },
        { u"use"_s, use }, { u"format"_s, true }, { u"isNew"_s, true },
    });
    return interleave(parts, diskBytes);
}

QVariantList manualDelete(const QVariantList &rows, int index, qint64 diskBytes)
{
    if (index < 0 || index >= rows.size() || isFree(rows.at(index).toMap()))
        return rows;
    QVariantList left = rows;
    left.removeAt(index);
    return interleave(partsOf(left), diskBytes);
}

QStringList manualUses(const QVariantMap &row)
{
    if (isFree(row))
        return {};
    if (row.value(u"isNew"_s).toBool())
        return { u"/"_s, u"/home"_s, u"efi"_s, QString() };
    if (row.value(u"esp"_s).toBool())
        return { u"efi"_s, QString() };
    return { u"/"_s, u"/home"_s, QString() };
}

QVariantList manualUse(const QVariantList &rows, int index, const QString &use)
{
    if (index < 0 || index >= rows.size() || !manualUses(rows.at(index).toMap()).contains(use))
        return rows;
    QVariantList changed = rows;
    for (int i = 0; i < changed.size(); ++i) {
        QVariantMap row = changed.at(i).toMap();
        if (isFree(row))
            continue;
        const bool isNew = row.value(u"isNew"_s).toBool();
        if (i == index) {
            row[u"use"_s] = use;
            // Un /home existant se garde, sauf si son format ne convient pas
            row[u"format"_s] = isNew || use == u"/"
                || (use == u"/home" && !row.value(u"homeUsable"_s).toBool());
        } else if (!use.isEmpty() && row.value(u"use"_s).toString() == use) {
            row[u"use"_s] = QString();
            row[u"format"_s] = isNew;
        }
        if (isNew)
            row[u"fstype"_s] = row.value(u"use"_s).toString() == u"efi" ? u"vfat"_s : u"ext4"_s;
        changed[i] = row;
    }
    return changed;
}

QVariantList manualFormat(const QVariantList &rows, int index, bool format)
{
    QVariantMap row = rows.value(index).toMap();
    const QString use = row.value(u"use"_s).toString();
    if (row.isEmpty() || isFree(row) || row.value(u"isNew"_s).toBool() || row.value(u"esp"_s).toBool()
        || use == u"/" || (use == u"/home" && !row.value(u"homeUsable"_s).toBool()))
        return rows;
    row[u"format"_s] = format;
    QVariantList changed = rows;
    changed[index] = row;
    return changed;
}

QString manualProblem(const QVariantList &rows)
{
    const QVariantMap root = holder(rows, u"/"_s);
    const QVariantMap efi = holder(rows, u"efi"_s);
    if (root.isEmpty())
        return u"root"_s;
    const bool shared = keepsEsp(rows);
    const qint64 size = root.value(u"size"_s).toLongLong();
    if (size < MinimumDiskBytes)
        return u"rootSmall"_s;
    // Une marge de 1 Mio : une partition existante peut commencer entre deux
    const qint64 margin = root.value(u"isNew"_s).toBool() ? 0 : MiB;
    if (shared && size < MinimumPlaceBytes + margin)
        return u"rootSmallShared"_s;
    if (efi.isEmpty())
        return u"efi"_s;
    if (!shared && efi.value(u"size"_s).toLongLong() < MinimumEfiBytes)
        return u"efiSmall"_s;
    return {};
}

QVariantList plannedLayout(const QVariantMap &disk, const QString &mode, const QString &partition,
                           const QVariantList &rows)
{
    const QVariantList layout = disk.value(u"layout"_s).toList();
    const qint64 diskBytes = disk.value(u"size"_s).toLongLong();
    QVariantList result;
    const auto system = [&result](qint64 size, bool shared) {
        result.append(planned(shared ? u"boot"_s : u"efi"_s, GiB));
        result.append(planned(u"system"_s, size - GiB));
    };
    if (mode == u"disk") {
        system(diskBytes, false);
        return result;
    }
    if (mode == u"manual") {
        const bool shared = keepsEsp(rows);
        for (const QVariant &value : rows) {
            const QVariantMap row = value.toMap();
            const qint64 size = row.value(u"size"_s).toLongLong();
            const QString use = row.value(u"use"_s).toString();
            if (isFree(row)) {
                result.append(planned(u"free"_s, size));
            } else if (use == u"/") {
                if (shared)
                    result.append(planned(u"boot"_s, GiB));
                result.append(planned(u"system"_s, shared ? size - GiB : size));
            } else if (!use.isEmpty()) {
                result.append(planned(use == u"efi" ? u"efi"_s : u"home"_s, size, row));
            } else {
                const bool data = row.value(u"isNew"_s).toBool() || row.value(u"format"_s).toBool();
                result.append(planned(data ? u"data"_s : u"kept"_s, size, row));
            }
        }
        return result;
    }

    const bool shared = !disk.value(u"esp"_s).toString().isEmpty();
    // Le plus grand espace libre, comme sgdisk -F et -E
    int largest = -1;
    for (int i = 0; i < layout.size(); ++i) {
        const QVariantMap row = layout.at(i).toMap();
        if (isFree(row) && (largest < 0 || row.value(u"size"_s).toLongLong()
                                > layout.at(largest).toMap().value(u"size"_s).toLongLong()))
            largest = i;
    }
    for (int i = 0; i < layout.size(); ++i) {
        const QVariantMap row = layout.at(i).toMap();
        const qint64 size = row.value(u"size"_s).toLongLong();
        if ((mode == u"free" && i == largest)
            || (mode == u"partition" && !isFree(row) && row.value(u"path"_s).toString() == partition))
            system(size, shared);
        else
            result.append(planned(isFree(row) ? u"free"_s : u"kept"_s, size, row));
    }
    return result;
}

QVariantList lostPartitions(const QVariantMap &disk, const QString &mode, const QString &partition,
                            const QVariantList &rows)
{
    QVariantList lost;
    const QVariantList parts = partsOf(disk.value(u"layout"_s).toList());
    for (const QVariant &value : parts) {
        const QString path = value.toMap().value(u"path"_s).toString();
        bool gone = mode == u"disk" || (mode == u"partition" && path == partition);
        if (mode == u"manual") {
            const auto now = std::find_if(rows.begin(), rows.end(), [&path](const QVariant &row) {
                return !isFree(row.toMap()) && row.toMap().value(u"path"_s).toString() == path;
            });
            gone = now == rows.end() || now->toMap().value(u"format"_s).toBool();
        }
        if (gone)
            lost.append(value);
    }
    return lost;
}

QVariantList parseSupportedLocales(const QByteArray &supported)
{
    QVariantList locales;
    QSet<QString> seen;
    for (const QByteArray &raw : supported.split('\n')) {
        // « fr_CA.UTF-8 UTF-8 »
        const QList<QByteArray> fields = raw.trimmed().split(' ');
        if (fields.size() != 2 || fields.at(1) != "UTF-8" || !fields.at(0).endsWith(".UTF-8"))
            continue;
        const QString id = QString::fromLatin1(fields.at(0));
        if (seen.contains(id))
            continue;
        seen.insert(id);

        const QString name = id.chopped(6);   // sans « .UTF-8 »
        const QLocale locale(name);
        // « C » et « POSIX » ne sont pas des langues à proposer
        if (locale.language() == QLocale::C && (name == u"C"_s || name == u"POSIX"_s))
            continue;
        // Sans nom lisible (« bhb_IN »), rien à proposer
        QString label = locale.nativeLanguageName();
        if (label.isEmpty() || locale.language() == QLocale::C)
            continue;
        // Le pays seulement si Qt connaît bien celui demandé : pour yi_US,
        // il se rabat sur l'Ukraine
        const QString territory = locale.nativeTerritoryName();
        const QString asked = name.section(u'_', 1).section(u'@', 0, 0);
        if (!asked.isEmpty() && !territory.isEmpty() && locale.name().section(u'_', 1) == asked)
            label = u"%1 (%2)"_s.arg(label, territory);
        if (name.contains(u'@'))
            label += u" — %1"_s.arg(name.section(u'@', 1));
        locales.append(QVariantMap { { u"id"_s, id }, { u"label"_s, label } });
    }
    sortByLabel(locales);
    std::stable_sort(locales.begin(), locales.end(), [](const QVariant &a, const QVariant &b) {
        return localeRank(a.toMap().value(u"id"_s).toString())
            < localeRank(b.toMap().value(u"id"_s).toString());
    });
    return locales;
}

QString usernameProblem(const QString &name, const QSet<QString> &taken)
{
    static const QRegularExpression pattern(u"^[a-z_][a-z0-9_-]{0,31}$"_s);
    if (name.isEmpty())
        return u"empty"_s;
    if (name.size() > 32)
        return u"long"_s;
    if (!name.front().isLower() && name.front() != u'_')
        return u"start"_s;
    if (!pattern.match(name).hasMatch())
        return u"characters"_s;
    if (name == u"root" || taken.contains(name))
        return u"taken"_s;
    return {};
}

QString hostnameProblem(const QString &name)
{
    static const QRegularExpression pattern(u"^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?$"_s);
    if (name.isEmpty())
        return u"empty"_s;
    if (!pattern.match(name).hasMatch())
        return u"characters"_s;
    return {};
}

QString suggestUsername(const QString &fullName)
{
    // Premier mot, sans accents ni caractères interdits
    const QString first = fullName.trimmed().section(u' ', 0, 0);
    QString result;
    for (const QChar character : first.normalized(QString::NormalizationForm_D).toLower()) {
        if ((character >= u'a' && character <= u'z') || (character.isDigit() && !result.isEmpty())
            || character == u'-' || character == u'_')
            result += character;
    }
    return result.left(32);
}

QString suggestHostname(const QString &username)
{
    QString base = username.toLower();
    base.replace(u'_', u'-');
    base.remove(QRegularExpression(u"[^a-z0-9-]"_s));
    while (base.startsWith(u'-'))
        base.remove(0, 1);
    base = base.left(40);
    while (base.endsWith(u'-'))
        base.chop(1);
    return base.isEmpty() ? u"nashi-pc"_s : base + u"-pc"_s;
}

QString liveSearchUuid(const QString &commandLine)
{
    static const QRegularExpression pattern(u"(?:^|\\s)archisosearchuuid=([0-9A-Za-z-]+)(?:\\s|$)"_s);
    return pattern.match(commandLine).captured(1);
}

QSet<QString> passwdNames(const QByteArray &passwd)
{
    QSet<QString> names;
    for (const QByteArray &line : passwd.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon > 0)
            names.insert(QString::fromUtf8(line.left(colon)));
    }
    return names;
}

QString inputMethodFor(const QString &locale)
{
    const QString name = locale.section(u'.', 0, 0);
    const QString language = name.section(u'_', 0, 0);
    if (language == "ja"_L1)
        return u"mozc"_s;
    if (language == "ko"_L1)
        return u"hangul"_s;
    if (language == "zh"_L1) {
        // Taïwan et Hong Kong écrivent en zhuyin (chewing), le reste en pinyin
        const QString territory = name.section(u'_', 1);
        return territory == "TW"_L1 || territory == "HK"_L1 ? u"chewing"_s : u"pinyin"_s;
    }
    return {};
}

QByteArray configText(const QVariantMap &choices, const QString &passwordHash)
{
    const QString mode = choices.value(u"mode"_s, u"disk"_s).toString();
    QHash<QString, QString> manual;
    if (mode == u"manual")
        manual = manualSettings(choices.value(u"diskLayout"_s).toList(), choices.value(u"manual"_s).toList());
    // Le /home d'un autre disque, si le plan n'en a pas un sur celui-ci
    if (!manual.contains(u"HOME_PARTITION"_s))
        manual[u"HOME_PARTITION"_s] = choices.value(u"homePartition"_s).toString();

    const std::pair<const char *, QString> lines[] = {
        { "DISK", choices.value(u"disk"_s).toString() },
        { "HOSTNAME", choices.value(u"hostname"_s).toString() },
        { "USERNAME", choices.value(u"username"_s).toString() },
        { "FULLNAME", choices.value(u"fullName"_s).toString() },
        { "PASSWORD_HASH", passwordHash },
        { "LOCALE", choices.value(u"locale"_s).toString() },
        { "KEYMAP_LAYOUT", choices.value(u"layout"_s).toString() },
        { "KEYMAP_VARIANT", choices.value(u"variant"_s).toString() },
        { "TIMEZONE", choices.value(u"timezone"_s).toString() },
        { "AUTOLOGIN", choices.value(u"autologin"_s).toBool() ? u"1"_s : u"0"_s },
        { "MODE", mode },
        { "PARTITION", choices.value(u"partition"_s).toString() },
        { "ENCRYPT", choices.value(u"encrypt"_s).toBool() ? u"1"_s : u"0"_s },
        { "UPDATE", choices.value(u"update"_s).toBool() ? u"1"_s : u"0"_s },
        { "HOME_PARTITION", manual.value(u"HOME_PARTITION"_s) },
        { "HOME_FORMAT", manual.value(u"HOME_FORMAT"_s, u"0"_s) },
        { "DELETE", manual.value(u"DELETE"_s) },
        { "FORMAT", manual.value(u"FORMAT"_s) },
        { "CREATE", manual.value(u"CREATE"_s) },
        { "ROOT_PARTITION", manual.value(u"ROOT_PARTITION"_s) },
        { "EFI_PARTITION", manual.value(u"EFI_PARTITION"_s) },
        { "INPUT_METHOD", inputMethodFor(choices.value(u"locale"_s).toString()) },
    };

    QByteArray text;
    for (const auto &[key, value] : lines) {
        if (value.contains(u'\n') || value.contains(u'\r'))
            return {};
        text += key;
        text += '=';
        text += value.toUtf8();
        text += '\n';
    }
    return text;
}

Event parseEvent(const QString &line)
{
    Event event;
    const QString keyword = line.section(u' ', 0, 0);
    const QString rest = line.section(u' ', 1);
    if (keyword == u"step" && !rest.isEmpty()) {
        event.type = Event::Step;
        event.step = rest.trimmed();
    } else if (keyword == u"progress") {
        bool ok = false;
        const int value = rest.trimmed().toInt(&ok);
        if (ok) {
            event.type = Event::Progress;
            event.progress = std::clamp(value, 0, 100);
        }
    } else if (keyword == u"warning" && !rest.isEmpty()) {
        event.type = Event::Warning;
        event.code = rest.trimmed();
    } else if (keyword == u"error") {
        event.type = Event::Error;
        event.code = rest.section(u' ', 0, 0);
        event.detail = rest.section(u' ', 1);
    } else if (line.trimmed() == u"done") {
        event.type = Event::Done;
    }
    return event;
}

}
