#include "editorio.h"

#include <algorithm>

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QVariantMap>
#include <QSet>
#include <QDir>
#include <QHash>
#include <QSaveFile>
#include <QStringDecoder>
#include <QStringEncoder>

namespace EditorIO {

namespace {

const QString Utf8 = QStringLiteral("UTF-8");
const QString Utf8Bom = QStringLiteral("UTF-8 BOM");
const QString Utf16Le = QStringLiteral("UTF-16LE");
const QString Utf16Be = QStringLiteral("UTF-16BE");
const QString Latin1 = QStringLiteral("ISO-8859-1");

QString decode(QStringConverter::Encoding encoding, QByteArrayView data, bool *ok = nullptr)
{
    QStringDecoder decoder(encoding, QStringConverter::Flag::Stateless);
    QString text = decoder.decode(data);
    if (ok)
        *ok = !decoder.hasError();
    return text;
}

} // namespace

qint64 modifiedTime(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() ? info.lastModified().toMSecsSinceEpoch() : -1;
}

TextFile read(const QString &path)
{
    TextFile file;
    const QFileInfo info(path);
    if (!info.exists()) {
        file.error = QCoreApplication::translate("EditorIO", "Ce fichier n'existe pas.");
        return file;
    }
    if (info.isDir()) {
        file.error = QCoreApplication::translate("EditorIO", "C'est un dossier.");
        return file;
    }
    if (info.size() > MaxFileSize) {
        file.error = QCoreApplication::translate("EditorIO", "Ce fichier est trop gros pour l'éditeur (plus de 32 Mo).");
        return file;
    }

    QFile input(path);
    if (!input.open(QIODevice::ReadOnly)) {
        file.error = QCoreApplication::translate("EditorIO", "Lecture impossible : %1").arg(input.errorString());
        return file;
    }
    const QByteArray data = input.readAll();
    file.modified = info.lastModified().toMSecsSinceEpoch();

    const QByteArrayView view(data);
    if (view.startsWith("\xEF\xBB\xBF")) {
        file.encoding = Utf8Bom;
        file.text = decode(QStringConverter::Utf8, view.sliced(3));
    } else if (view.startsWith("\xFF\xFE")) {
        file.encoding = Utf16Le;
        file.text = decode(QStringConverter::Utf16LE, view.sliced(2));
    } else if (view.startsWith("\xFE\xFF")) {
        file.encoding = Utf16Be;
        file.text = decode(QStringConverter::Utf16BE, view.sliced(2));
    } else {
        // Un octet nul au début : fichier binaire, pas du texte
        if (view.first(qMin<qsizetype>(view.size(), 8192)).contains('\0')) {
            file.error = QCoreApplication::translate("EditorIO", "Ce fichier n'est pas du texte.");
            return file;
        }
        bool ok = false;
        file.text = decode(QStringConverter::Utf8, view, &ok);
        // Ancien fichier en Latin-1 : chaque octet est un caractère
        if (!ok) {
            file.encoding = Latin1;
            file.text = decode(QStringConverter::Latin1, view);
        }
    }

    if (file.text.contains(QLatin1String("\r\n"))) {
        file.crlf = true;
        file.text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    }
    return file;
}

WriteResult write(const QString &path, const QString &text, const QString &encoding, bool crlf)
{
    WriteResult result;
    result.encoding = encoding;

    QString content = text;
    if (crlf)
        content.replace(QLatin1Char('\n'), QLatin1String("\r\n"));

    if (result.encoding == Latin1) {
        const bool fits = std::all_of(content.cbegin(), content.cend(),
            [](QChar c) { return c.unicode() <= 0xFF; });
        if (!fits)
            result.encoding = Utf8;
    }

    QByteArray data;
    if (result.encoding == Utf8Bom) {
        data = QByteArray("\xEF\xBB\xBF") + content.toUtf8();
    } else if (result.encoding == Utf16Le || result.encoding == Utf16Be) {
        QStringEncoder encoder(result.encoding == Utf16Le ? QStringConverter::Utf16LE : QStringConverter::Utf16BE,
            QStringConverter::Flag::WriteBom);
        data = encoder.encode(content);
    } else if (result.encoding == Latin1) {
        data = content.toLatin1();
    } else {
        result.encoding = Utf8;
        data = content.toUtf8();
    }

    QSaveFile output(path);
    // Dossier en lecture seule mais fichier modifiable : écriture directe
    output.setDirectWriteFallback(true);
    if (!output.open(QIODevice::WriteOnly)) {
        result.error = QCoreApplication::translate("EditorIO", "Enregistrement impossible : %1").arg(output.errorString());
        return result;
    }
    if (output.write(data) != data.size() || !output.commit()) {
        result.error = QCoreApplication::translate("EditorIO", "Enregistrement impossible : %1").arg(output.errorString());
        return result;
    }
    result.modified = modifiedTime(path);
    return result;
}

QStringList languages()
{
    return {
        QStringLiteral("Texte"),
        QStringLiteral("C / C++"),
        QStringLiteral("CMake"),
        QStringLiteral("Configuration"),
        QStringLiteral("CSS"),
        QStringLiteral("HTML"),
        QStringLiteral("JavaScript"),
        QStringLiteral("JSON"),
        QStringLiteral("Markdown"),
        QStringLiteral("Python"),
        QStringLiteral("QML"),
        QStringLiteral("Rust"),
        QStringLiteral("Shell"),
    };
}

QString languageFor(const QString &fileName)
{
    static const QHash<QString, QString> byName = {
        { QStringLiteral("cmakelists.txt"), QStringLiteral("CMake") },
        { QStringLiteral("pkgbuild"), QStringLiteral("Shell") },
        { QStringLiteral(".bashrc"), QStringLiteral("Shell") },
        { QStringLiteral(".bash_profile"), QStringLiteral("Shell") },
        { QStringLiteral(".profile"), QStringLiteral("Shell") },
        { QStringLiteral(".zshrc"), QStringLiteral("Shell") },
        { QStringLiteral(".gitconfig"), QStringLiteral("Configuration") },
    };
    static const QHash<QString, QString> bySuffix = {
        { QStringLiteral("c"), QStringLiteral("C / C++") },
        { QStringLiteral("h"), QStringLiteral("C / C++") },
        { QStringLiteral("cc"), QStringLiteral("C / C++") },
        { QStringLiteral("cpp"), QStringLiteral("C / C++") },
        { QStringLiteral("cxx"), QStringLiteral("C / C++") },
        { QStringLiteral("hh"), QStringLiteral("C / C++") },
        { QStringLiteral("hpp"), QStringLiteral("C / C++") },
        { QStringLiteral("hxx"), QStringLiteral("C / C++") },
        { QStringLiteral("cmake"), QStringLiteral("CMake") },
        { QStringLiteral("conf"), QStringLiteral("Configuration") },
        { QStringLiteral("cfg"), QStringLiteral("Configuration") },
        { QStringLiteral("ini"), QStringLiteral("Configuration") },
        { QStringLiteral("desktop"), QStringLiteral("Configuration") },
        { QStringLiteral("service"), QStringLiteral("Configuration") },
        { QStringLiteral("toml"), QStringLiteral("Configuration") },
        { QStringLiteral("css"), QStringLiteral("CSS") },
        { QStringLiteral("scss"), QStringLiteral("CSS") },
        { QStringLiteral("html"), QStringLiteral("HTML") },
        { QStringLiteral("htm"), QStringLiteral("HTML") },
        { QStringLiteral("xml"), QStringLiteral("HTML") },
        { QStringLiteral("svg"), QStringLiteral("HTML") },
        { QStringLiteral("ui"), QStringLiteral("HTML") },
        { QStringLiteral("js"), QStringLiteral("JavaScript") },
        { QStringLiteral("mjs"), QStringLiteral("JavaScript") },
        { QStringLiteral("cjs"), QStringLiteral("JavaScript") },
        { QStringLiteral("jsx"), QStringLiteral("JavaScript") },
        { QStringLiteral("ts"), QStringLiteral("JavaScript") },
        { QStringLiteral("tsx"), QStringLiteral("JavaScript") },
        { QStringLiteral("json"), QStringLiteral("JSON") },
        { QStringLiteral("md"), QStringLiteral("Markdown") },
        { QStringLiteral("markdown"), QStringLiteral("Markdown") },
        { QStringLiteral("py"), QStringLiteral("Python") },
        { QStringLiteral("pyw"), QStringLiteral("Python") },
        { QStringLiteral("qml"), QStringLiteral("QML") },
        { QStringLiteral("rs"), QStringLiteral("Rust") },
        { QStringLiteral("sh"), QStringLiteral("Shell") },
        { QStringLiteral("bash"), QStringLiteral("Shell") },
        { QStringLiteral("zsh"), QStringLiteral("Shell") },
    };

    const QString name = fileName.section(QLatin1Char('/'), -1).toLower();
    if (const auto found = byName.constFind(name); found != byName.cend())
        return *found;
    // « fichier.desktop.in » : le suffixe utile est avant « .in »
    QString base = name;
    if (base.endsWith(QLatin1String(".in")))
        base.chop(3);
    const qsizetype dot = base.lastIndexOf(QLatin1Char('.'));
    if (dot > 0) {
        if (const auto found = bySuffix.constFind(base.mid(dot + 1)); found != bySuffix.cend())
            return *found;
    }
    return QStringLiteral("Texte");
}

QString commentToken(const QString &language)
{
    static const QHash<QString, QString> tokens {
        { QStringLiteral("C / C++"), QStringLiteral("//") },
        { QStringLiteral("JavaScript"), QStringLiteral("//") },
        { QStringLiteral("QML"), QStringLiteral("//") },
        { QStringLiteral("Rust"), QStringLiteral("//") },
        { QStringLiteral("Python"), QStringLiteral("#") },
        { QStringLiteral("Shell"), QStringLiteral("#") },
        { QStringLiteral("CMake"), QStringLiteral("#") },
        { QStringLiteral("Configuration"), QStringLiteral("#") },
    };
    return tokens.value(language);
}

QString newLineIndent(const QString &before, const QString &unit)
{
    qsizetype length = 0;
    while (length < before.size() && (before.at(length) == u' ' || before.at(length) == u'\t'))
        ++length;
    QString indentation = before.left(length);
    const QString trimmed = before.trimmed();
    if (!trimmed.isEmpty() && QStringLiteral("{[(:").contains(trimmed.back()))
        indentation += unit;
    return indentation;
}

double fuzzyScore(const QString &text, const QString &query)
{
    const QString lower = text.toLower();
    qsizetype at = 0;
    int run = 0;
    double total = 0;
    for (const QChar c : query) {
        const qsizetype found = lower.indexOf(c, at);
        if (found < 0)
            return -1;
        run = found == at ? run + 1 : 0;
        const bool wordStart = found == 0 || QStringLiteral("/ .-_").contains(lower.at(found - 1));
        total += 1 + run * 2 + (wordStart ? 4 : 0);
        at = found + 1;
    }
    return total - lower.size() * 0.01;
}

QList<int> rank(const QStringList &texts, const QString &query, int limit)
{
    QString compact = query.toLower();
    compact.removeIf([](QChar c) { return c.isSpace(); });
    QList<std::pair<double, int>> scored;
    for (int i = 0; i < texts.size(); ++i) {
        const double value = fuzzyScore(texts.at(i), compact);
        if (value >= 0)
            scored.append({ value, i });
    }
    std::stable_sort(scored.begin(), scored.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
    QList<int> result;
    for (const auto &entry : std::as_const(scored)) {
        if (result.size() >= limit)
            break;
        result.append(entry.second);
    }
    return result;
}

QVariantList entries(const QString &folder, const QString &filter, bool showHidden)
{
    QVariantList result;
    // QDir("") désignerait le dossier courant
    if (folder.isEmpty())
        return result;

    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (showHidden)
        filters |= QDir::Hidden;
    const auto found = QDir(folder).entryInfoList(filters,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase | QDir::LocaleAware);
    for (const QFileInfo &info : found) {
        const QString name = info.fileName();
        if (!filter.isEmpty() && !name.contains(filter, Qt::CaseInsensitive))
            continue;
        result.append(QVariantMap {
            { QStringLiteral("name"), name },
            { QStringLiteral("path"), info.absoluteFilePath() },
            { QStringLiteral("isDir"), info.isDir() },
        });
    }
    return result;
}

namespace {

void appendTree(QVariantList &rows, const QString &folder, int depth, const QSet<QString> &open, bool showHidden)
{
    // Un lien vers un dossier parent ne fait pas tourner en rond
    if (depth > 32)
        return;
    for (const QVariant &value : entries(folder, {}, showHidden)) {
        QVariantMap row = value.toMap();
        const bool expanded = row.value(QStringLiteral("isDir")).toBool()
            && open.contains(row.value(QStringLiteral("path")).toString());
        row.insert(QStringLiteral("depth"), depth);
        row.insert(QStringLiteral("expanded"), expanded);
        rows.append(row);
        if (expanded)
            appendTree(rows, row.value(QStringLiteral("path")).toString(), depth + 1, open, showHidden);
    }
}

}

QVariantList tree(const QString &root, const QStringList &open, bool showHidden)
{
    QVariantList rows;
    appendTree(rows, root, 0, QSet<QString>(open.cbegin(), open.cend()), showHidden);
    return rows;
}

} // namespace EditorIO

