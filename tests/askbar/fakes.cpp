#include "fakes.h"

#include <QJSEngine>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

TestLog *TestLog::instance()
{
    static TestLog log;
    return &log;
}

TestLog *TestLog::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

void TestLog::add(const QString &call)
{
    instance()->m_calls.append(call);
    emit instance()->changed();
}

void TestLog::clear()
{
    m_calls.clear();
    emit changed();
}

QString FakeLauncherSearch::calculate(const QString &text) const
{
    static const QRegularExpression arithmetic(u"^[0-9+\\-*/(). ]*[0-9][0-9+\\-*/(). ]*[+\\-*/][0-9+\\-*/(). ]*$"_s);
    if (!arithmetic.match(text).hasMatch())
        return {};
    QJSEngine engine;
    const QJSValue value = engine.evaluate(text);
    return value.isNumber() ? value.toString() : QString();
}

FakeAppFilterModel::FakeAppFilterModel()
    : m_all { { u"org.nashi.Files"_s, u"Fichiers"_s },
              { u"org.nashi.Terminal"_s, u"Terminal"_s },
              { u"org.nashi.Text"_s, u"Texte"_s },
              { u"org.nashi.Calculator"_s, u"Calculatrice"_s } }
{
}

QVariant FakeAppFilterModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_shown.size())
        return {};
    const App &app = m_shown.at(index.row());
    switch (role) {
    case DesktopId:
        return app.id;
    case AppName:
        return app.name;
    case AppIcon:
        return u"application-x-executable"_s;
    default:
        return {};
    }
}

QHash<int, QByteArray> FakeAppFilterModel::roleNames() const
{
    return { { DesktopId, "desktopId" }, { AppName, "appName" }, { AppIcon, "appIcon" } };
}

void FakeAppFilterModel::setSearchText(const QString &text)
{
    beginResetModel();
    m_search = text;
    m_shown.clear();
    const QString wanted = text.trimmed().toLower();
    for (const App &app : std::as_const(m_all)) {
        if (!wanted.isEmpty() && app.name.toLower().startsWith(wanted))
            m_shown.append(app);
    }
    endResetModel();
    emit searchTextChanged();
}
