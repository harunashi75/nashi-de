#include "tableremote.h"

#include <QCoreApplication>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDateTime>

namespace {

class TableAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Table")
    Q_PROPERTY(QString Name READ name)
    Q_PROPERTY(QStringList Columns READ columns)
    // Ce que montre chaque ligne, les cases séparées par des tabulations
    Q_PROPERTY(QStringList Rows READ rows)
    Q_PROPERTY(qlonglong Stamp READ stamp)
    // « table » ou « page »
    Q_PROPERTY(QString Kind READ kind)

public:
    explicit TableAdaptor(TableRemote *remote) : QDBusAbstractAdaptor(remote), m_remote(remote) {}

    QString name() const
    {
        if (m_remote->page())
            return m_remote->page()->name();
        return m_remote->table() ? m_remote->table()->name() : QString();
    }
    QString kind() const { return m_remote->page() ? QStringLiteral("page") : QStringLiteral("table"); }
    QStringList columns() const { return m_remote->table() ? m_remote->table()->columns() : QStringList(); }
    qlonglong stamp() const { return m_remote->stamp(); }
    QStringList rows() const
    {
        QStringList rows;
        if (TableDocument *table = m_remote->table()) {
            for (int r = 0; r < table->count(); ++r)
                rows.append(table->data(table->index(r), TableDocument::ShownRole).toStringList().join(u'\t'));
        }
        return rows;
    }

public slots:
    void Ask(const QString &verb, const QString &value)
    {
        if (m_remote->page())
            emit m_remote->pageAsked(m_remote->page(), verb, value);
        else if (m_remote->table())
            emit m_remote->asked(m_remote->table(), verb, value);
    }

private:
    TableRemote *m_remote;
};

}

TableRemote::TableRemote(QObject *parent) : QObject(parent)
{
    new TableAdaptor(this);
    auto bus = QDBusConnection::sessionBus();
    bus.registerObject(QStringLiteral("/org/nashi/Table"), this, QDBusConnection::ExportAdaptors);
    bus.registerService(QStringLiteral("org.nashi.Table.instance%1").arg(QCoreApplication::applicationPid()));
}

void TableRemote::activated(TableDocument *table)
{
    m_table = table;
    m_lastIsPage = false;
    m_stamp = QDateTime::currentMSecsSinceEpoch();
}

void TableRemote::activatedPage(PageDocument *page)
{
    m_page = page;
    m_lastIsPage = true;
    m_stamp = QDateTime::currentMSecsSinceEpoch();
}

#include "tableremote.moc"
