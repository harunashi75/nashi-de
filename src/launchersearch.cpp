#include "launchersearch.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QQueue>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QThreadPool>
#include <QUrl>
#include <QXmlStreamReader>

#include <cmath>


namespace {

constexpr double Pi = 3.14159265358979323846;
constexpr double Euler = 2.71828182845904523536;

// Analyse récursive descendante, sans eval : rien d'autre qu'un calcul
class Parser
{
public:
    explicit Parser(const QString &text)
        : m_text(text)
    {
    }

    std::optional<double> parse()
    {
        const auto value = expression();
        skipSpaces();
        if (!value || m_pos != m_text.size())
            return std::nullopt;
        return value;
    }

private:
    void skipSpaces()
    {
        while (m_pos < m_text.size() && m_text.at(m_pos).isSpace())
            ++m_pos;
    }

    // Prend le caractère c s'il est le suivant
    bool take(QChar c)
    {
        skipSpaces();
        if (m_pos < m_text.size() && m_text.at(m_pos) == c) {
            ++m_pos;
            return true;
        }
        return false;
    }

    std::optional<double> expression()
    {
        auto value = term();
        while (value) {
            if (take(QLatin1Char('+'))) {
                const auto right = term();
                if (!right)
                    return std::nullopt;
                *value += *right;
            } else if (take(QLatin1Char('-'))) {
                const auto right = term();
                if (!right)
                    return std::nullopt;
                *value -= *right;
            } else {
                break;
            }
        }
        return value;
    }

    std::optional<double> term()
    {
        auto value = power();
        while (value) {
            if (take(QLatin1Char('*'))) {
                const auto right = power();
                if (!right)
                    return std::nullopt;
                *value *= *right;
            } else if (take(QLatin1Char('/'))) {
                const auto right = power();
                if (!right || *right == 0)
                    return std::nullopt;
                *value /= *right;
            } else if (take(QLatin1Char('%'))) {
                const auto right = power();
                if (!right || *right == 0)
                    return std::nullopt;
                *value = std::fmod(*value, *right);
            } else {
                break;
            }
        }
        return value;
    }

    // ^ associatif à droite, plus fort que le signe : -2^2 = -4
    std::optional<double> power()
    {
        skipSpaces();
        if (take(QLatin1Char('-'))) {
            const auto value = power();
            return value ? std::optional(-*value) : std::nullopt;
        }
        if (take(QLatin1Char('+')))
            return power();
        auto base = primary();
        if (base && take(QLatin1Char('^'))) {
            const auto exponent = power();
            if (!exponent)
                return std::nullopt;
            return std::pow(*base, *exponent);
        }
        return base;
    }

    std::optional<double> primary()
    {
        skipSpaces();
        if (m_pos >= m_text.size())
            return std::nullopt;

        if (take(QLatin1Char('('))) {
            const auto value = expression();
            if (!value || !take(QLatin1Char(')')))
                return std::nullopt;
            return value;
        }

        const QChar c = m_text.at(m_pos);
        if (c.isDigit() || c == QLatin1Char('.')) {
            const qsizetype start = m_pos;
            while (m_pos < m_text.size() && (m_text.at(m_pos).isDigit() || m_text.at(m_pos) == QLatin1Char('.')))
                ++m_pos;
            // Exposant : 1.5e3
            if (m_pos + 1 < m_text.size() && (m_text.at(m_pos) == QLatin1Char('e') || m_text.at(m_pos) == QLatin1Char('E'))
                && (m_text.at(m_pos + 1).isDigit() || m_text.at(m_pos + 1) == QLatin1Char('-'))) {
                m_pos += 2;
                while (m_pos < m_text.size() && m_text.at(m_pos).isDigit())
                    ++m_pos;
            }
            bool ok = false;
            const double value = m_text.mid(start, m_pos - start).toDouble(&ok);
            return ok ? std::optional(value) : std::nullopt;
        }

        if (c.isLetter()) {
            const qsizetype start = m_pos;
            while (m_pos < m_text.size() && m_text.at(m_pos).isLetter())
                ++m_pos;
            const QString name = m_text.mid(start, m_pos - start).toLower();
            if (name == QLatin1String("pi") || name == QStringLiteral("π"))
                return Pi;
            if (name == QLatin1String("e"))
                return Euler;
            if (!take(QLatin1Char('(')))
                return std::nullopt;
            const auto argument = expression();
            if (!argument || !take(QLatin1Char(')')))
                return std::nullopt;
            const double x = *argument;
            if (name == QLatin1String("sqrt") || name == QLatin1String("racine"))
                return x < 0 ? std::nullopt : std::optional(std::sqrt(x));
            if (name == QLatin1String("sin"))
                return std::sin(x);
            if (name == QLatin1String("cos"))
                return std::cos(x);
            if (name == QLatin1String("tan"))
                return std::tan(x);
            if (name == QLatin1String("ln"))
                return x <= 0 ? std::nullopt : std::optional(std::log(x));
            if (name == QLatin1String("log"))
                return x <= 0 ? std::nullopt : std::optional(std::log10(x));
            if (name == QLatin1String("abs"))
                return std::abs(x);
            if (name == QLatin1String("round"))
                return std::round(x);
            return std::nullopt;
        }

        if (c == QChar(0x03C0)) { // π
            ++m_pos;
            return Pi;
        }
        return std::nullopt;
    }

    const QString m_text;
    qsizetype m_pos = 0;
};

QString normalized(QString text)
{
    text = text.trimmed();
    if (text.startsWith(QLatin1Char('=')))
        text.remove(0, 1);
    text.replace(QChar(0x00D7), QLatin1Char('*')); // ×
    text.replace(QChar(0x00F7), QLatin1Char('/')); // ÷
    text.replace(QChar(0x2212), QLatin1Char('-')); // −
    text.replace(QLatin1Char(','), QLatin1Char('.'));
    // Espaces des milliers : « 1 000 »
    text.remove(QChar(0x00A0));
    text.remove(QChar(0x202F));
    return text;
}

// Dossiers lourds et sans intérêt pour une recherche par nom
bool skippedFolder(const QString &name)
{
    static const QSet<QString> names = {
        QStringLiteral("node_modules"), QStringLiteral("build"), QStringLiteral("__pycache__"),
        QStringLiteral("target"), QStringLiteral("venv"), QStringLiteral("dist"),
    };
    return names.contains(name);
}

} // namespace

LauncherSearch::LauncherSearch(QObject *parent)
    : QObject(parent)
{
}

std::optional<double> LauncherSearch::evaluate(const QString &expression)
{
    const QString text = normalized(expression);
    if (text.isEmpty())
        return std::nullopt;
    const auto value = Parser(text).parse();
    if (!value || !std::isfinite(*value))
        return std::nullopt;
    return value;
}

QString LauncherSearch::spoken(const QString &text)
{
    QString result = text.simplified().toLower();
    const auto replace = [&result](const QString &pattern, const QString &with) {
        result.replace(QRegularExpression(pattern, QRegularExpression::UseUnicodePropertiesOption), with);
    };
    replace(QStringLiteral(R"(^(?:combien (?:font|fait|[cç]a fait)|calcule[rz]?(?:[- ]moi)?|calculate|what(?: is|'s|’s)|how much is) +)"), {});
    replace(QStringLiteral(R"([ ?=]+$)"), {});
    replace(QStringLiteral(R"((?:la )?(?:racine(?: carr[ée]e)?|square root)(?: de| of)? +(\d+(?:[.,]\d+)?))"), QStringLiteral("sqrt(\\1)"));
    replace(QStringLiteral(R"((\d+(?:[.,]\d+)?) *(?:%|pour ?cent|percent) +(?:de|of) +)"), QStringLiteral("\\1/100*"));
    replace(QStringLiteral(R"( +(?:au carr[ée]|squared))"), QStringLiteral("^2"));
    // Entre deux nombres seulement : « plus » reste un mot ailleurs
    const std::pair<const char *, const char *> operators[] = {
        { "fois|multipli[ée] par|times|multiplied by|x", "*" },
        { "divis[ée] par|divided by", "/" },
        { "plus", "+" },
        { "moins|minus", "-" },
        { "puissance|to the power of", "^" },
    };
    for (const auto &[words, sign] : operators) {
        replace(QStringLiteral(R"((?<=[\d)]) +(?:%1) +(?=[\d(s-]))").arg(QString::fromUtf8(words)),
                QString::fromLatin1(sign));
    }
    return result;
}

QString LauncherSearch::calculate(const QString &text) const
{
    const QString expression = normalized(spoken(text));
    // Un nombre seul (« 2024 », « -3 ») n'est pas un calcul
    static const QRegularExpression operation(QStringLiteral(R"([-+*/%^(]|[a-zA-Zπ])"));
    static const QRegularExpression plainNumber(QStringLiteral(R"(^[-+]?[\d.]+$)"));
    if (!expression.contains(operation) || plainNumber.match(expression).hasMatch())
        return {};
    // Lettres sans parenthèse : un mot à chercher, pas une constante
    static const QRegularExpression wordOnly(QStringLiteral(R"(^[a-zA-Z]+$)"));
    if (wordOnly.match(expression).hasMatch())
        return {};

    const auto value = evaluate(expression);
    if (!value)
        return {};

    double result = *value;
    if (std::abs(result) < 1e-12)
        result = 0;
    const QLocale locale;
    if (std::abs(result) < 1e15 && result == std::round(result))
        return locale.toString(qlonglong(result));
    QString formatted = locale.toString(result, 'g', 12);
    return formatted;
}

QStringList LauncherSearch::findFiles(const QString &root, const QString &recentList,
    const QString &query, int limit)
{
    QStringList found;
    if (query.isEmpty() || limit <= 0)
        return found;
    QSet<QString> seen;

    // Fichiers récents d'abord (liste partagée par les apps Qt, GTK, KDE)
    QFile recent(recentList);
    if (recent.open(QIODevice::ReadOnly)) {
        QXmlStreamReader xml(&recent);
        QStringList recentPaths;
        while (!xml.atEnd()) {
            if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("bookmark")) {
                const QUrl url(xml.attributes().value(QLatin1String("href")).toString());
                if (url.isLocalFile())
                    recentPaths.prepend(url.toLocalFile());
            }
        }
        // Les plus récents sont à la fin du fichier
        for (const QString &path : std::as_const(recentPaths)) {
            if (found.size() >= limit)
                break;
            if (!QFileInfo(path).fileName().contains(query, Qt::CaseInsensitive) || seen.contains(path)
                || !QFileInfo::exists(path))
                continue;
            seen.insert(path);
            found.append(path);
        }
    }

    // Puis le dossier racine, en largeur : les fichiers proches d'abord
    constexpr int MaxFolders = 6000;
    constexpr int MaxDepth = 8;
    QQueue<QPair<QString, int>> queue;
    queue.enqueue({ root, 0 });
    int visited = 0;
    while (!queue.isEmpty() && found.size() < limit && visited < MaxFolders) {
        const auto [folder, depth] = queue.dequeue();
        ++visited;
        const auto entries = QDir(folder).entryInfoList(
            QDir::AllEntries | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &info : entries) {
            const QString name = info.fileName();
            if (info.isDir()) {
                if (depth + 1 <= MaxDepth && !skippedFolder(name))
                    queue.enqueue({ info.absoluteFilePath(), depth + 1 });
            }
            if (found.size() < limit && name.contains(query, Qt::CaseInsensitive)) {
                const QString path = info.absoluteFilePath();
                if (!seen.contains(path)) {
                    seen.insert(path);
                    found.append(path);
                }
            }
        }
    }
    return found;
}

void LauncherSearch::searchFiles(const QString &text)
{
    const QString query = text.trimmed();
    const quint64 generation = ++*m_latest;
    if (query.size() < 2) {
        m_searching = false;
        m_files.clear();
        emit filesChanged();
        return;
    }
    m_searching = true;
    emit filesChanged();

    const QString home = QDir::homePath();
    const QString recentList = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/recently-used.xbel");
    const auto latest = m_latest;
    // LauncherSearch vit autant que le shell : il sert de contexte au retour
    QThreadPool::globalInstance()->start([this, latest, generation, home, recentList, query] {
        // Recherche dépassée par une frappe plus récente : abandon
        if (*latest != generation)
            return;
        const QStringList paths = findFiles(home, recentList, query, 8);
        QMetaObject::invokeMethod(this, [this, generation, paths, home] {
            if (*m_latest != generation)
                return;
            QVariantList files;
            for (const QString &path : paths) {
                const QFileInfo info(path);
                QString folder = info.absolutePath();
                if (folder.startsWith(home))
                    folder.replace(0, home.size(), QStringLiteral("~"));
                files.append(QVariantMap {
                    { QStringLiteral("name"), info.fileName() },
                    { QStringLiteral("path"), path },
                    { QStringLiteral("folder"), folder },
                    { QStringLiteral("isDir"), info.isDir() },
                });
            }
            m_files = files;
            m_searching = false;
            emit filesChanged();
        }, Qt::QueuedConnection);
    });
}
