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
    explicit TableAdaptor(TableRemote *remote) : QDBusAbstractAdaptor(remote), m_remote(remote)
    {
        connect(remote, &TableRemote::Changed, this, &TableAdaptor::Changed);
    }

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

signals:
    void Changed();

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
    m_announce.setSingleShot(true);
    m_announce.setInterval(200);
    connect(&m_announce, &QTimer::timeout, this, &TableRemote::Changed);
}

void TableRemote::follow(QObject *document)
{
    const auto changed = [this] {
        if (!m_announce.isActive())
            m_announce.start();
    };
    changed();
    // Déjà suivi : une seule fois par document
    if (document->property("nashiFollowed").toBool())
        return;
    document->setProperty("nashiFollowed", true);
    connect(document, &QObject::destroyed, this, changed);
    if (auto *table = qobject_cast<TableDocument *>(document)) {
        connect(table, &TableDocument::changed, this, changed);
        connect(table, &TableDocument::columnsChanged, this, changed);
        connect(table, &TableDocument::pathChanged, this, changed);
        // Le filtre et le tri changent les lignes montrées
        connect(table, &QAbstractItemModel::modelReset, this, changed);
        connect(table, &QAbstractItemModel::layoutChanged, this, changed);
        connect(table, &QAbstractItemModel::dataChanged, this, changed);
        connect(table, &QAbstractItemModel::rowsInserted, this, changed);
        connect(table, &QAbstractItemModel::rowsRemoved, this, changed);
    } else if (auto *page = qobject_cast<PageDocument *>(document)) {
        connect(page, &PageDocument::pathChanged, this, changed);
    }
}

void TableRemote::activated(TableDocument *table)
{
    m_table = table;
    m_lastIsPage = false;
    m_stamp = QDateTime::currentMSecsSinceEpoch();
    if (table)
        follow(table);
}

void TableRemote::activatedPage(PageDocument *page)
{
    m_page = page;
    m_lastIsPage = true;
    m_stamp = QDateTime::currentMSecsSinceEpoch();
    if (page)
        follow(page);
}

#include "tableremote.moc"
