#include "calculator.h"

#include <QLocale>
#include <QRegularExpression>
#include <QSettings>

#include <cmath>

namespace {

constexpr int MaxLength = 160;
constexpr int MaxHistory = 40;

// Descente récursive : somme > produit > pourcentage > atome
struct Parser
{
    const QString &text;
    qsizetype position = 0;
    bool ok = true;

    QChar peek() const { return position < text.size() ? text.at(position) : QChar(); }
    bool take(QLatin1Char c)
    {
        if (peek() != c)
            return false;
        ++position;
        return true;
    }
    static bool isDigit(QChar c) { return c >= u'0' && c <= u'9'; }

    double number()
    {
        const qsizetype start = position;
        while (isDigit(peek()))
            ++position;
        if (take(QLatin1Char('.'))) {
            while (isDigit(peek()))
                ++position;
        }
        // Exposant, présent quand on reprend un très grand résultat
        if (position > start && peek() == u'e') {
            ++position;
            if (!take(QLatin1Char('+')))
                take(QLatin1Char('-'));
            while (isDigit(peek()))
                ++position;
        }
        bool valid = false;
        const double value = QStringView(text).mid(start, position - start).toDouble(&valid);
        ok = ok && valid;
        return value;
    }

    double atom()
    {
        if (take(QLatin1Char('-')))
            return -atom();
        if (take(QLatin1Char('+')))
            return atom();
        if (take(QLatin1Char('('))) {
            const double value = sum();
            ok = take(QLatin1Char(')')) && ok;
            return value;
        }
        return number();
    }

    double factor()
    {
        double value = atom();
        while (take(QLatin1Char('%')))
            value /= 100;
        return value;
    }

    double product()
    {
        double value = factor();
        for (;;) {
            if (take(QLatin1Char('*')))
                value *= factor();
            else if (take(QLatin1Char('/')))
                value /= factor();
            else
                return value;
        }
    }

    double sum()
    {
        double value = product();
        for (;;) {
            if (take(QLatin1Char('+')))
                value += product();
            else if (take(QLatin1Char('-')))
                value -= product();
            else
                return value;
        }
    }
};

}

Calculator::Calculator(const QString &historyPath, QObject *parent)
    : QObject(parent)
    , m_historyPath(historyPath)
{
    m_history = QSettings(m_historyPath, QSettings::IniFormat).value(QStringLiteral("history")).toList();
}

std::optional<QString> Calculator::evaluate(const QString &expression)
{
    if (expression.size() > MaxLength)
        return std::nullopt;
    Parser parser{ expression };
    const double value = parser.sum();
    if (!parser.ok || parser.position != expression.size() || !std::isfinite(value))
        return std::nullopt;
    // « + 0.0 » évite d'afficher « -0 »
    return QString::number(value + 0.0, 'g', 12);
}

QString Calculator::pretty(QString text)
{
    // Séparateur décimal de la langue : « , » en français, « . » en anglais
    return text.replace(u'*', u'×').replace(u'/', u'÷').replace(u'.', QLocale().decimalPoint()).replace(u'-', u'−')
        .replace(QStringLiteral("e−"), QStringLiteral("e-"));
}

QString Calculator::display() const
{
    if (m_error)
        return tr("Erreur");
    return m_expression.isEmpty() ? QStringLiteral("0") : pretty(m_expression);
}

void Calculator::press(const QString &key)
{
    if (key == u"C") {
        m_expression.clear();
        m_previous.clear();
        m_done = m_error = false;
    } else if (key == u"=") {
        if (m_expression.isEmpty() || m_error || m_done)
            return;
        const auto result = evaluate(m_expression);
        m_previous = m_expression;
        if (result) {
            m_history.prepend(QVariantMap{ { QStringLiteral("expression"), m_expression },
                                           { QStringLiteral("result"), *result } });
            if (m_history.size() > MaxHistory)
                m_history.resize(MaxHistory);
            saveHistory();
            m_previous += QStringLiteral(" =");
            m_expression = *result;
            m_done = true;
        } else {
            m_error = true;
        }
    } else if (key == u"⌫") {
        if (m_error)
            m_expression.clear();
        else
            m_expression.chop(1);
        m_error = m_done = false;
        m_previous.clear();
    } else if (key == u"±") {
        if (m_error)
            return;
        if (m_expression.startsWith(u"-(") && m_expression.endsWith(u')'))
            m_expression = m_expression.mid(2, m_expression.size() - 3);
        else
            m_expression = u"-(" + (m_expression.isEmpty() ? QStringLiteral("0") : m_expression) + u')';
        m_done = false;
        m_previous.clear();
    } else if (key.size() == 1 && QStringLiteral("0123456789.()+-*/%").contains(key)) {
        // Après un résultat, un chiffre recommence ; un opérateur continue
        if (m_error || (m_done && QStringLiteral("0123456789.(").contains(key))) {
            m_expression.clear();
            m_error = false;
        }
        if (m_done)
            m_previous.clear();
        m_done = false;
        // Pas de zéro de tête : « 0 » puis « 5 » donne « 5 »
        static const QRegularExpression loneZero(QStringLiteral("(^|[^0-9.])0$"));
        if (key.at(0).isDigit() && loneZero.match(m_expression).hasMatch())
            m_expression.chop(1);
        if (m_expression.size() < MaxLength)
            m_expression += key;
    } else {
        return;
    }
    emit changed();
}

bool Calculator::compute(const QString &expression)
{
    static const QRegularExpression percentOf(QStringLiteral("%\\s*(?:de|of)\\b"),
        QRegularExpression::CaseInsensitiveOption);
    QString text = expression;
    text.replace(percentOf, QStringLiteral("%*"));
    text.replace(u'×', u'*').replace(u'÷', u'/').replace(u'−', u'-').replace(u',', u'.');
    text.remove(u' ');
    if (text.isEmpty() || !evaluate(text))
        return false;
    m_expression = text;
    m_done = m_error = false;
    press(QStringLiteral("="));
    return true;
}

void Calculator::forget(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    m_history.removeAt(index);
    saveHistory();
}

void Calculator::recall(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    const QVariantMap entry = m_history.at(index).toMap();
    m_expression = entry.value(QStringLiteral("result")).toString();
    m_previous = entry.value(QStringLiteral("expression")).toString() + QStringLiteral(" =");
    m_done = true;
    m_error = false;
    emit changed();
}

void Calculator::clearHistory()
{
    m_history.clear();
    saveHistory();
}

void Calculator::saveHistory()
{
    QSettings(m_historyPath, QSettings::IniFormat).setValue(QStringLiteral("history"), m_history);
    emit historyChanged();
}
