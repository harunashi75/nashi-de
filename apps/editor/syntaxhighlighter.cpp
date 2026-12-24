#include "syntaxhighlighter.h"

#include <QFont>

namespace {

// Chaînes et nombres communs à presque tous les langages
const QString DoubleQuoted = QStringLiteral(R"("(?:\\.|[^"\\])*")");
const QString SingleQuoted = QStringLiteral(R"('(?:\\.|[^'\\])*')");
const QString NumberPattern = QStringLiteral(
    R"(\b(?:0[xXbBoO][\da-fA-F_]+|\d[\d_']*(?:\.\d+)?(?:[eE][+-]?\d+)?)[a-zA-Z]*\b)");

QString words(const QStringList &list)
{
    return QStringLiteral("\\b(?:%1)\\b").arg(list.join(QLatin1Char('|')));
}

const QStringList JsKeywords = {
    "async", "await", "break", "case", "catch", "class", "const", "continue", "default",
    "delete", "do", "else", "export", "extends", "false", "finally", "for", "from", "function",
    "if", "import", "in", "instanceof", "interface", "let", "new", "null", "of", "return",
    "static", "super", "switch", "this", "throw", "true", "try", "type", "typeof", "undefined",
    "var", "void", "while", "yield",
};

} // namespace

SyntaxHighlighter::SyntaxHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document)
{
    updateFormats();
}

QColor SyntaxHighlighter::color(Kind kind, bool dark, const QColor &accent)
{
    // Calme : les mots du langage prennent l'accent (la lumière), les chaînes
    // sont sauge et les nombres terre cuite, à distance des cinq accents ;
    // les commentaires pâles et penchés, le reste à l'encre
    switch (kind) {
    case Keyword:
    case Heading:
    case Tag:
        return accent;
    case String:
        return QColor(dark ? "#a9c3a0" : "#4c7043");
    case Number:
        return QColor(dark ? "#d9a691" : "#965740");
    case Comment:
        return QColor(dark ? "#6a6863" : "#a19e97");
    case Emphasis:
        break;
    }
    return {};
}

void SyntaxHighlighter::setLanguage(const QString &language)
{
    if (language == m_language)
        return;
    m_language = language;
    buildRules();
    rehighlight();
}

void SyntaxHighlighter::setDark(bool dark)
{
    if (dark == m_dark)
        return;
    m_dark = dark;
    updateFormats();
    rehighlight();
}

void SyntaxHighlighter::setAccent(const QColor &accent)
{
    if (accent == m_accent)
        return;
    m_accent = accent;
    updateFormats();
    rehighlight();
}

void SyntaxHighlighter::updateFormats()
{
    for (int kind = Keyword; kind <= Emphasis; ++kind) {
        QTextCharFormat format;
        const QColor c = color(Kind(kind), m_dark, m_accent);
        if (c.isValid())
            format.setForeground(c);
        if (kind == Heading || kind == Emphasis)
            format.setFontWeight(QFont::Bold);
        if (kind == Comment)
            format.setFontItalic(true);
        m_formats[kind] = format;
    }
}

void SyntaxHighlighter::buildRules()
{
    m_rules.clear();
    const auto add = [this](const QString &pattern, Kind kind, const QString &end = {}) {
        m_rules.append({ QRegularExpression(pattern), kind, end });
    };
    const QString &l = m_language;

    // L'ordre compte quand deux règles commencent au même endroit :
    // commentaires et chaînes d'abord.
    if (l == QLatin1String("C / C++")) {
        add(QStringLiteral("//.*"), Comment);
        add(QStringLiteral(R"(/\*)"), Comment, QStringLiteral("*/"));
        add(QStringLiteral(R"(^\s*#\s*\w+)"), Tag);
        add(QStringLiteral(R"((?<=#include)\s*<[^>]*>)"), String);
        add(DoubleQuoted, String);
        add(SingleQuoted, String);
        add(words({ "alignas", "auto", "bool", "break", "case", "catch", "char", "class", "const",
            "constexpr", "continue", "default", "delete", "do", "double", "else", "enum",
            "explicit", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int",
            "long", "mutable", "namespace", "new", "noexcept", "nullptr", "operator", "override",
            "private", "protected", "public", "qsizetype", "return", "short", "signed", "sizeof",
            "static", "static_cast", "struct", "switch", "template", "this", "throw", "true", "try",
            "typedef", "typename", "union", "unsigned", "using", "virtual", "void", "volatile",
            "while", "emit", "signals", "slots", "Q_OBJECT", "Q_PROPERTY", "Q_INVOKABLE" }),
            Keyword);
        add(NumberPattern, Number);
    } else if (l == QLatin1String("JavaScript") || l == QLatin1String("QML")) {
        add(QStringLiteral("//.*"), Comment);
        add(QStringLiteral(R"(/\*)"), Comment, QStringLiteral("*/"));
        add(DoubleQuoted, String);
        add(SingleQuoted, String);
        add(QStringLiteral("`"), String, QStringLiteral("`"));
        QStringList keywords = JsKeywords;
        if (l == QLatin1String("QML")) {
            keywords << "alias" << "component" << "pragma" << "property" << "readonly" << "required"
                     << "signal" << "as" << "on";
            add(QStringLiteral(R"(\b[A-Z]\w*(?=\s*\{))"), Tag);
            add(QStringLiteral(R"(\b[a-z][\w.]*(?=\s*:(?!:)))"), Tag);
        }
        add(words(keywords), Keyword);
        add(NumberPattern, Number);
    } else if (l == QLatin1String("Python")) {
        add(QStringLiteral("#.*"), Comment);
        add(QStringLiteral(R"((?:\b[rRbBuUfF]{1,2})?""")"), String, QStringLiteral(R"(""")"));
        add(QStringLiteral(R"((?:\b[rRbBuUfF]{1,2})?''')"), String, QStringLiteral("'''"));
        add(QStringLiteral(R"((?:\b[rRbBuUfF]{1,2})?)") + DoubleQuoted, String);
        add(QStringLiteral(R"((?:\b[rRbBuUfF]{1,2})?)") + SingleQuoted, String);
        add(QStringLiteral(R"(^\s*@[\w.]+)"), Tag);
        add(words({ "and", "as", "assert", "async", "await", "break", "class", "continue", "def",
            "del", "elif", "else", "except", "False", "finally", "for", "from", "global", "if",
            "import", "in", "is", "lambda", "match", "None", "nonlocal", "not", "or", "pass",
            "print", "raise", "return", "self", "True", "try", "while", "with", "yield" }),
            Keyword);
        add(NumberPattern, Number);
    } else if (l == QLatin1String("Shell")) {
        add(QStringLiteral(R"((?:^|(?<=\s))#.*)"), Comment);
        add(DoubleQuoted, String);
        add(QStringLiteral("'[^']*'"), String);
        add(QStringLiteral(R"(\$\{[^}]*\}|\$\w+|\$[@#?$!*0-9-])"), Tag);
        add(words({ "case", "do", "done", "elif", "else", "esac", "export", "fi", "for",
            "function", "if", "in", "local", "readonly", "return", "select", "then", "until",
            "while", "echo", "exit", "set", "shift", "source", "unset" }),
            Keyword);
        add(NumberPattern, Number);
    } else if (l == QLatin1String("Rust")) {
        add(QStringLiteral("//.*"), Comment);
        add(QStringLiteral(R"(/\*)"), Comment, QStringLiteral("*/"));
        add(DoubleQuoted, String);
        add(QStringLiteral(R"('(?:\\.|[^'\\])')"), String);
        add(QStringLiteral(R"(#!?\[[^\]]*\])"), Tag);
        add(QStringLiteral(R"(\b\w+!)"), Tag);
        add(words({ "as", "async", "await", "break", "const", "continue", "crate", "dyn", "else",
            "enum", "extern", "false", "fn", "for", "if", "impl", "in", "let", "loop", "match",
            "mod", "move", "mut", "pub", "ref", "return", "self", "Self", "static", "struct",
            "super", "trait", "true", "type", "unsafe", "use", "where", "while" }),
            Keyword);
        add(NumberPattern, Number);
    } else if (l == QLatin1String("HTML")) {
        add(QStringLiteral("<!--"), Comment, QStringLiteral("-->"));
        add(QStringLiteral(R"(<[!?/]?[\w:.-]+)"), Tag);
        add(QStringLiteral(R"([?/]?>)"), Tag);
        add(DoubleQuoted, String);
        add(SingleQuoted, String);
        add(QStringLiteral(R"(&[#\w]+;)"), Number);
        add(QStringLiteral(R"(\b[\w:.-]+(?=\s*=\s*["']))"), Keyword);
    } else if (l == QLatin1String("CSS")) {
        add(QStringLiteral(R"(/\*)"), Comment, QStringLiteral("*/"));
        add(QStringLiteral("//.*"), Comment);
        add(DoubleQuoted, String);
        add(SingleQuoted, String);
        add(QStringLiteral(R"(@[\w-]+)"), Keyword);
        add(QStringLiteral(R"([\w-]+(?=\s*:[^:{;]*[;}]|\s*:\s*$))"), Tag);
        add(QStringLiteral(R"(#[\da-fA-F]{3,8}\b)"), Number);
        add(QStringLiteral(R"((?<![\w-])-?\d*\.?\d+(?:%|[a-z]+)?)"), Number);
        add(QStringLiteral(R"(!important\b)"), Keyword);
    } else if (l == QLatin1String("JSON")) {
        add(DoubleQuoted + QStringLiteral(R"((?=\s*:))"), Tag);
        add(DoubleQuoted, String);
        add(words({ "true", "false", "null" }), Keyword);
        add(QStringLiteral(R"(-?\b\d+(?:\.\d+)?(?:[eE][+-]?\d+)?\b)"), Number);
    } else if (l == QLatin1String("Markdown")) {
        add(QStringLiteral("^```"), String, QStringLiteral("```"));
        add(QStringLiteral("^#{1,6}\\s.*"), Heading);
        add(QStringLiteral("^\\s*>.*"), Comment);
        add(QStringLiteral(R"(^\s*(?:[-*+]|\d+[.)])(?=\s))"), Tag);
        add(QStringLiteral("`[^`]+`"), String);
        add(QStringLiteral(R"(!?\[[^\]]*\]\([^)]*\))"), Tag);
        add(QStringLiteral(R"(\*\*[^*]+\*\*|__[^_]+__)"), Emphasis);
    } else if (l == QLatin1String("CMake")) {
        add(QStringLiteral("#.*"), Comment);
        add(DoubleQuoted, String);
        add(QStringLiteral(R"(\$\{[^}]*\})"), Tag);
        add(QStringLiteral(R"(^\s*\w+(?=\s*\())"), Keyword);
        add(QStringLiteral(R"(\b[A-Z][A-Z0-9_]{2,}\b)"), Number);
    } else if (l == QLatin1String("Configuration")) {
        add(QStringLiteral(R"(^\s*[#;].*)"), Comment);
        add(QStringLiteral(R"(^\s*\[[^\]]*\])"), Tag);
        add(QStringLiteral(R"(^\s*[^=\s#;\[][^=]*?(?=\s*=))"), Keyword);
        add(DoubleQuoted, String);
        add(words({ "true", "false", "yes", "no", "on", "off" }), Number);
    }
}

qsizetype SyntaxHighlighter::spanEnd(const Rule &rule, const QString &text, qsizetype from) const
{
    qsizetype at = from;
    while (true) {
        const qsizetype found = text.indexOf(rule.end, at);
        if (found < 0)
            return -1;
        // Dans une chaîne, une fin précédée d'un nombre impair de « \ » est échappée
        qsizetype slashes = 0;
        if (rule.kind == String) {
            for (qsizetype i = found - 1; i >= from && text.at(i) == QLatin1Char('\\'); --i)
                ++slashes;
        }
        if (slashes % 2 == 0)
            return found + rule.end.size();
        at = found + 1;
    }
}

void SyntaxHighlighter::highlightBlock(const QString &text)
{
    setCurrentBlockState(0);
    if (m_rules.isEmpty())
        return;

    const qsizetype length = text.size();
    qsizetype pos = 0;

    // Suite d'un passage commencé sur une ligne précédente
    const int previous = previousBlockState();
    if (previous > 0 && previous <= m_rules.size()) {
        const Rule &rule = m_rules.at(previous - 1);
        const qsizetype end = spanEnd(rule, text, 0);
        if (end < 0) {
            setFormat(0, int(length), m_formats[rule.kind]);
            setCurrentBlockState(previous);
            return;
        }
        setFormat(0, int(end), m_formats[rule.kind]);
        pos = end;
    }

    // Prochaine correspondance de chaque règle : recherchée de nouveau
    // seulement quand la position l'a dépassée (-2 : pas encore cherchée)
    const qsizetype count = m_rules.size();
    QList<QRegularExpressionMatch> matches(count);
    QList<qsizetype> starts(count, -2);

    while (pos < length) {
        qsizetype best = -1;
        qsizetype bestStart = length;
        for (qsizetype i = 0; i < count; ++i) {
            if (starts[i] == -1)
                continue;
            if (starts[i] < pos) {
                matches[i] = m_rules.at(i).pattern.match(text, pos);
                starts[i] = matches[i].hasMatch() && matches[i].capturedLength() > 0
                    ? matches[i].capturedStart() : -1;
                if (starts[i] == -1)
                    continue;
            }
            if (starts[i] < bestStart) {
                bestStart = starts[i];
                best = i;
            }
        }
        if (best < 0)
            break;

        const Rule &rule = m_rules.at(best);
        const qsizetype matchEnd = matches[best].capturedEnd();
        if (rule.end.isEmpty()) {
            setFormat(int(bestStart), int(matchEnd - bestStart), m_formats[rule.kind]);
            pos = matchEnd;
            continue;
        }
        const qsizetype end = spanEnd(rule, text, matchEnd);
        if (end < 0) {
            setFormat(int(bestStart), int(length - bestStart), m_formats[rule.kind]);
            setCurrentBlockState(int(best) + 1);
            return;
        }
        setFormat(int(bestStart), int(end - bestStart), m_formats[rule.kind]);
        pos = end;
    }
}
