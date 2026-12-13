#include "subtitlefile.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringDecoder>

#include <algorithm>

namespace {

// Placeholders pour garder <b>, <i>, <u> pendant le nettoyage
constexpr QChar kOpen(0x01);
constexpr QChar kClose(0x02);

// Texte brut ou HTML léger → texte pour Text.StyledText
QString clean(QString text)
{
    text.replace(QStringLiteral("\r"), QString());
    static const QRegularExpression keep(QStringLiteral("<(/?)([biuBIU])>"));
    text.replace(keep, QString(kOpen) + QStringLiteral("\\1\\2") + QString(kClose));
    static const QRegularExpression tags(QStringLiteral("<[^>]*>"));
    text.remove(tags);
    // Balises de style ASS {\an8}, {\i1}…
    static const QRegularExpression ass(QStringLiteral("\\{[^}]*\\}"));
    text.remove(ass);
    text.replace(QStringLiteral("&"), QStringLiteral("&amp;"));
    text.replace(QStringLiteral("<"), QStringLiteral("&lt;"));
    text.replace(QStringLiteral(">"), QStringLiteral("&gt;"));
    text.replace(kOpen, QLatin1Char('<'));
    text.replace(kClose, QLatin1Char('>'));
    text.replace(QStringLiteral("\\N"), QStringLiteral("\n"));
    text.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
    text.replace(QStringLiteral("\\h"), QStringLiteral(" "));
    text.replace(QStringLiteral("\n"), QStringLiteral("<br>"));
    return text.trimmed();
}

// 00:01:02,345 ou 01:02.345 ou 1:02:03.4 (ASS)
qint64 parseTime(const QString &raw)
{
    QString value = raw.trimmed();
    value.replace(QLatin1Char(','), QLatin1Char('.'));
    const QStringList parts = value.split(QLatin1Char(':'));
    if (parts.size() < 2 || parts.size() > 3)
        return -1;
    double seconds = 0;
    bool ok = true;
    for (const QString &part : parts) {
        seconds = seconds * 60 + part.toDouble(&ok);
        if (!ok)
            return -1;
    }
    return qRound64(seconds * 1000);
}

void sortCues(QList<SubtitleFile::Cue> &cues)
{
    std::stable_sort(cues.begin(), cues.end(), [](const auto &a, const auto &b) { return a.start < b.start; });
}

// SRT et WebVTT : blocs séparés par une ligne vide, ligne « début --> fin »
QList<SubtitleFile::Cue> parseBlocks(const QString &content)
{
    QList<SubtitleFile::Cue> cues;
    const QStringList lines = QString(content).replace(QStringLiteral("\r\n"), QStringLiteral("\n"))
        .replace(QLatin1Char('\r'), QLatin1Char('\n')).split(QLatin1Char('\n'));
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const qsizetype arrow = lines[i].indexOf(QStringLiteral("-->"));
        if (arrow < 0)
            continue;
        const qint64 start = parseTime(lines[i].left(arrow));
        // Après la flèche : fin, puis éventuellement des réglages WebVTT
        const qint64 end = parseTime(lines[i].mid(arrow + 3).trimmed().section(QLatin1Char(' '), 0, 0));
        if (start < 0 || end < 0)
            continue;
        QStringList text;
        while (i + 1 < lines.size() && !lines[i + 1].trimmed().isEmpty())
            text << lines[++i];
        const QString shown = clean(text.join(QLatin1Char('\n')));
        if (!shown.isEmpty())
            cues.append({ start, end, shown });
    }
    return cues;
}

QList<SubtitleFile::Cue> parseAss(const QString &content)
{
    QList<SubtitleFile::Cue> cues;
    int startColumn = 1, endColumn = 2, textColumn = 9, fields = 10;
    for (const QString &line : content.split(QLatin1Char('\n'))) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(QStringLiteral("Format:"), Qt::CaseInsensitive)) {
            const QStringList names = trimmed.mid(7).split(QLatin1Char(','));
            for (qsizetype n = 0; n < names.size(); ++n) {
                const QString name = names[n].trimmed().toLower();
                if (name == QStringLiteral("start"))
                    startColumn = n;
                else if (name == QStringLiteral("end"))
                    endColumn = n;
                else if (name == QStringLiteral("text"))
                    textColumn = n;
            }
            fields = names.size();
        } else if (trimmed.startsWith(QStringLiteral("Dialogue:"), Qt::CaseInsensitive)) {
            // Le texte est le dernier champ et peut contenir des virgules
            const QStringList columns = trimmed.mid(9).split(QLatin1Char(','));
            if (columns.size() < fields || textColumn >= fields)
                continue;
            const qint64 start = parseTime(columns[startColumn]);
            const qint64 end = parseTime(columns[endColumn]);
            if (start < 0 || end < 0)
                continue;
            const QString shown = clean(QStringList(columns.mid(textColumn)).join(QLatin1Char(',')));
            if (!shown.isEmpty())
                cues.append({ start, end, shown });
        }
    }
    sortCues(cues);
    return cues;
}

// {début}{fin}Texte|Deuxième ligne, en numéros d'image
QList<SubtitleFile::Cue> parseMicroDvd(const QString &content, double fps)
{
    QList<SubtitleFile::Cue> cues;
    static const QRegularExpression line(QStringLiteral("^\\{(\\d+)\\}\\{(\\d+)\\}(.*)$"));
    for (const QString &raw : content.split(QLatin1Char('\n'))) {
        const QRegularExpressionMatch match = line.match(raw.trimmed());
        if (!match.hasMatch())
            continue;
        QString text = match.captured(3);
        text.replace(QLatin1Char('|'), QStringLiteral("\\N"));
        const QString shown = clean(text);
        if (!shown.isEmpty()) {
            cues.append({ qRound64(match.captured(1).toDouble() * 1000 / fps),
                qRound64(match.captured(2).toDouble() * 1000 / fps), shown });
        }
    }
    return cues;
}

// [mm:ss.xx]Parole : une ligne dure jusqu'à la suivante
QList<SubtitleFile::Cue> parseLrc(const QString &content)
{
    QList<SubtitleFile::Cue> cues;
    static const QRegularExpression stamp(QStringLiteral("\\[(\\d+):(\\d+(?:[.:]\\d+)?)\\]"));
    for (const QString &raw : content.split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        QList<qint64> starts;
        qsizetype end = 0;
        auto matches = stamp.globalMatch(line);
        while (matches.hasNext()) {
            const auto match = matches.next();
            QString seconds = match.captured(2);
            seconds.replace(QLatin1Char(':'), QLatin1Char('.'));
            starts << qRound64((match.captured(1).toDouble() * 60 + seconds.toDouble()) * 1000);
            end = match.capturedEnd();
        }
        const QString text = clean(line.mid(end));
        for (qint64 start : starts)
            cues.append({ start, start, text });
    }
    sortCues(cues);
    for (qsizetype i = 0; i < cues.size(); ++i)
        cues[i].end = i + 1 < cues.size() ? cues[i + 1].start : cues[i].start + 8000;
    cues.removeIf([](const auto &cue) { return cue.text.isEmpty(); });
    return cues;
}

}

QString SubtitleFile::decode(const QByteArray &data)
{
    if (data.startsWith("\xFF\xFE") || data.startsWith("\xFE\xFF")) {
        QStringDecoder utf16(QStringDecoder::Utf16);
        return utf16.decode(data);
    }
    QStringDecoder utf8(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString text = utf8.decode(data);
    if (!utf8.hasError()) {
        // BOM éventuel
        return text.startsWith(QChar(0xFEFF)) ? text.mid(1) : text;
    }
    // Les vieux fichiers français sont presque toujours en Windows-1252
    QStringDecoder latin(QStringConverter::Latin1);
    return latin.decode(data);
}

QList<SubtitleFile::Cue> SubtitleFile::parse(const QString &content, const QString &suffix, double fps)
{
    const QString type = suffix.toLower();
    QList<Cue> cues;
    if (type == QStringLiteral("ass") || type == QStringLiteral("ssa"))
        cues = parseAss(content);
    else if (type == QStringLiteral("lrc"))
        cues = parseLrc(content);
    else if (type == QStringLiteral("sub"))
        cues = parseMicroDvd(content, fps);
    else
        cues = parseBlocks(content);
    // Un fichier .sub ou .txt peut aussi être du SRT
    if (cues.isEmpty() && type != QStringLiteral("lrc"))
        cues = parseBlocks(content);
    sortCues(cues);
    return cues;
}

bool SubtitleFile::load(const QUrl &file)
{
    QFile device(file.toLocalFile());
    // Un fichier de sous-titres fait quelques centaines de ko
    if (!device.open(QIODevice::ReadOnly) || device.size() > 20 * 1024 * 1024) {
        clear();
        return false;
    }
    m_cues = parse(decode(device.readAll()), QFileInfo(device).suffix());
    m_source = m_cues.isEmpty() ? QUrl() : file;
    emit changed();
    return !m_cues.isEmpty();
}

void SubtitleFile::clear()
{
    if (m_cues.isEmpty() && m_source.isEmpty())
        return;
    m_cues.clear();
    m_source.clear();
    emit changed();
}

QString SubtitleFile::textAt(qint64 milliseconds) const
{
    // Dernier sous-titre commencé, puis on remonte un peu pour les chevauchements
    auto after = std::upper_bound(m_cues.begin(), m_cues.end(), milliseconds,
        [](qint64 time, const Cue &cue) { return time < cue.start; });
    QStringList shown;
    int looked = 0;
    while (after != m_cues.begin() && looked++ < 4) {
        --after;
        if (milliseconds < after->end)
            shown.prepend(after->text);
    }
    return shown.join(QStringLiteral("<br>"));
}
