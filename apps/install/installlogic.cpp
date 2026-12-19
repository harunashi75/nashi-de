#include "installlogic.h"

#include "collation.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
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
        QList<std::pair<qint64, qint64>> extents;
        const QJsonArray children = device.value(u"children"_s).toArray();
        for (const QJsonValue &childValue : children) {
            const QJsonObject child = childValue.toObject();
            if (child.value(u"type"_s).toString() != u"part")
                continue;
            const qint64 partSize = sizeOf(child);
            const QJsonValue start = child.value(u"start"_s);
            if (!start.isNull() && !start.isUndefined())
                extents.append({ start.isString() ? start.toString().toLongLong() : qint64(start.toDouble()), partSize });
            const bool isEsp = child.value(u"parttype"_s).toString().toLower() == QLatin1String(EspType);
            if (isEsp && esp.isEmpty())
                esp = child.value(u"path"_s).toString();
            const bool partMounted = anyChild(child, mounted);
            const bool partLive = !liveSource.isEmpty() && anyChild(child, [&](const QJsonObject &entry) {
                const QString kname = entry.value(u"kname"_s).toString();
                return entry.value(u"path"_s).toString() == liveSource
                    || (!kname.isEmpty() && u"/dev/"_s + kname == liveSource);
            });
            if (isEsp)
                continue;
            const QString fstype = child.value(u"fstype"_s).toString();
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

        disks.append(QVariantMap {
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
        { "MODE", choices.value(u"mode"_s, u"disk"_s).toString() },
        { "PARTITION", choices.value(u"partition"_s).toString() },
        { "ENCRYPT", choices.value(u"encrypt"_s).toBool() ? u"1"_s : u"0"_s },
        { "LIGHT", choices.value(u"light"_s).toBool() ? u"1"_s : u"0"_s },
        { "HOME_PARTITION", choices.value(u"homePartition"_s).toString() },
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
