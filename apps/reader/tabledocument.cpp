#include "tabledocument.h"

#include "collation.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <numeric>

using namespace Qt::StringLiterals;

namespace {

constexpr int MaxHistory = 100;

// « commun » avant « rare » : la rareté se trie par rang, pas par ordre
// alphabétique
int rank(const QString &text)
{
    static const QStringList ranks { u"commun"_s, u"rare"_s, u"épique"_s, u"légendaire"_s };
    return int(ranks.indexOf(text.trimmed().toLower()));
}

// Un nom de fichier libre : « Armures.ods », puis « Armures 2.ods »
QString freePath(const QDir &folder, const QString &name, const QString &suffix = u"ods"_s)
{
    QString path = folder.filePath(name + u'.' + suffix);
    for (int i = 2; QFileInfo::exists(path); ++i)
        path = folder.filePath(u"%1 %2.%3"_s.arg(name).arg(i).arg(suffix));
    return path;
}

QString cleanName(const QString &name)
{
    QString clean = name.simplified();
    clean.replace(u'/', u'-');
    while (clean.startsWith(u'.'))
        clean.remove(0, 1);
    return clean.left(80).trimmed();
}

}

TableDocument::TableDocument(QObject *parent)
    : QAbstractListModel(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(700);
    connect(&m_timer, &QTimer::timeout, this, &TableDocument::save);
}

TableDocument::~TableDocument()
{
    flush();
}

bool TableDocument::open(const QUrl &url)
{
    const QString path = url.toLocalFile();
    Ods::Sheet sheet;
    if (path.isEmpty() || !Ods::read(path, sheet))
        return false;
    flush();
    beginResetModel();
    if (sheet.columns.isEmpty()) {
        sheet.columns = { tr("nom"), tr("note") };
        sheet.rows = { QStringList(2) };
    }
    m_sheet = sheet;
    m_cells.reset();
    m_path = QFileInfo(path).absoluteFilePath();
    m_onDisk = true;
    m_written = QFileInfo(path).lastModified();
    m_history.clear();
    m_gesture.clear();
    ++m_revision;
    endResetModel();
    setState(Kept);
    emit pathChanged();
    emit columnsChanged();
    emit changed();
    return true;
}

void TableDocument::create(const QString &name, const QString &folder)
{
    flush();
    const QString wanted = cleanName(name);
    const QDir directory(folder.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) : folder);
    beginResetModel();
    m_sheet = {};
    m_sheet.ours = true;
    m_sheet.columns = { tr("nom"), tr("note") };
    m_sheet.rows = { QStringList(2) };
    m_cells.reset();
    QString title = wanted.isEmpty() ? tr("Tableau") : wanted;
    title[0] = title.at(0).toUpper();
    m_path = freePath(directory, title);
    m_onDisk = false;
    m_history.clear();
    ++m_revision;
    endResetModel();
    setState(Kept);
    emit pathChanged();
    emit columnsChanged();
    emit changed();
}

QString TableDocument::name() const
{
    return QFileInfo(m_path).completeBaseName();
}

QString TableDocument::folder() const
{
    return QFileInfo(m_path).dir().dirName();
}

QStringList TableDocument::emptyRow() const
{
    return QStringList(m_sheet.columns.size());
}

// Ce qu'il y avait avant le geste. Des frappes dans la même case ne font
// qu'un seul pas
void TableDocument::remember(const QString &gesture)
{
    if (!gesture.isEmpty() && gesture == m_gesture)
        return;
    m_gesture = gesture;
    m_history.append(m_sheet);
    if (m_history.size() > MaxHistory)
        m_history.removeFirst();
}

void TableDocument::modified(bool structure)
{
    m_cells.reset();
    ++m_revision;
    m_dirty = true;
    if (!structure)
        cellsChanged();
    if (m_state != ChangedElsewhere) {
        setState(Writing);
        m_timer.start();
    }
    emit changed();
}

// Un calcul peut dépendre de n'importe quelle case
void TableDocument::cellsChanged()
{
    if (!m_sheet.rows.isEmpty())
        emit dataChanged(index(0), index(count() - 1), { RawRole, ShownRole });
}

void TableDocument::set(int row, int column, const QString &text)
{
    if (readOnly() || row < 0 || row >= count() || column < 0 || column >= m_sheet.columns.size()
        || m_sheet.rows.at(row).value(column) == text)
        return;
    remember(u"%1:%2"_s.arg(row).arg(column));
    m_sheet.rows[row][column] = text;
    modified(false);
}

void TableDocument::addRow()
{
    if (readOnly() || count() >= Ods::MaxRows)
        return;
    remember();
    beginInsertRows({}, count(), count());
    m_sheet.rows.append(emptyRow());
    m_cells.reset();
    endInsertRows();
    modified(false);
}

void TableDocument::removeRow(int row)
{
    if (readOnly() || row < 0 || row >= count())
        return;
    remember();
    beginResetModel();
    m_sheet.rows.removeAt(row);
    for (QStringList &line : m_sheet.rows) {
        for (QString &cell : line)
            cell = Table::moved(cell, [row](int r) { return r == row ? -1 : r > row ? r - 1 : r; },
                                [](int c) { return c; }, true);
    }
    m_cells.reset();
    endResetModel();
    modified(true);
}

bool TableDocument::addColumn(const QString &name)
{
    if (readOnly() || m_sheet.columns.size() >= Ods::MaxColumns)
        return false;
    remember();
    beginResetModel();
    m_sheet.columns.append(name.simplified().isEmpty() ? tr("colonne") : name.simplified());
    for (QStringList &line : m_sheet.rows)
        line.append(QString());
    m_cells.reset();
    endResetModel();
    emit columnsChanged();
    modified(true);
    return true;
}

void TableDocument::renameColumn(int column, const QString &name)
{
    if (readOnly() || column < 0 || column >= m_sheet.columns.size() || name.simplified().isEmpty()
        || m_sheet.columns.at(column) == name.simplified())
        return;
    remember();
    m_sheet.columns[column] = name.simplified();
    emit columnsChanged();
    modified(false);
}

bool TableDocument::removeColumn(int column)
{
    if (readOnly() || column < 0 || column >= m_sheet.columns.size() || m_sheet.columns.size() == 1)
        return false;
    remember();
    beginResetModel();
    m_sheet.columns.removeAt(column);
    for (QStringList &line : m_sheet.rows) {
        line.removeAt(column);
        for (QString &cell : line)
            cell = Table::moved(cell, [](int r) { return r; },
                                [column](int c) { return c == column ? -1 : c > column ? c - 1 : c; }, true);
    }
    m_cells.reset();
    endResetModel();
    emit columnsChanged();
    modified(true);
    return true;
}

void TableDocument::sortBy(int column)
{
    if (readOnly() || column < 0 || column >= m_sheet.columns.size())
        return;
    Table::Evaluator cells(m_sheet.rows);
    QStringList keys;
    for (int r = 0; r < count(); ++r)
        keys.append(cells.shown(r, column).trimmed());
    QList<int> order(count());
    std::iota(order.begin(), order.end(), 0);
    const QCollator collator = Nashi::collator();
    // Les cases vides restent en bas
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        const QString &x = keys.at(a), &y = keys.at(b);
        if (x.isEmpty() || y.isEmpty())
            return !x.isEmpty() && y.isEmpty();
        if (rank(x) >= 0 && rank(y) >= 0)
            return rank(x) < rank(y);
        const auto i = Table::number(x), j = Table::number(y);
        if (i && j)
            return *i < *j;
        return collator.compare(x, y) < 0;
    });
    QList<int> place(count());
    for (int i = 0; i < order.size(); ++i)
        place[order.at(i)] = i;

    remember();
    beginResetModel();
    Table::Rows sorted;
    for (const int from : std::as_const(order)) {
        QStringList line = m_sheet.rows.at(from);
        for (QString &cell : line)
            cell = Table::moved(cell, [&place](int r) { return r >= 0 && r < place.size() ? place.at(r) : r; },
                                [](int c) { return c; }, false);
        sorted.append(line);
    }
    m_sheet.rows = sorted;
    m_cells.reset();
    endResetModel();
    modified(true);
}

bool TableDocument::paste(int row, int column, const QString &text)
{
    QString block = text;
    block.replace(u"\r\n"_s, u"\n"_s);
    while (block.endsWith(u'\n'))
        block.chop(1);
    if (!block.contains(u'\t') && !block.contains(u'\n'))
        return false;
    if (readOnly() || row < 0 || column < 0 || column >= m_sheet.columns.size())
        return true;
    remember();
    beginResetModel();
    const QStringList lines = block.split(u'\n');
    for (int i = 0; i < lines.size() && row + i < Ods::MaxRows; ++i) {
        while (row + i >= count())
            m_sheet.rows.append(emptyRow());
        const QStringList cells = lines.at(i).split(u'\t');
        for (int j = 0; j < cells.size() && column + j < m_sheet.columns.size(); ++j)
            m_sheet.rows[row + i][column + j] = cells.at(j);
    }
    m_cells.reset();
    endResetModel();
    modified(true);
    return true;
}

bool TableDocument::undo()
{
    if (m_history.isEmpty())
        return false;
    const QStringList before = m_sheet.columns;
    const Ods::Sheet previous = m_history.takeLast();
    // Sans reconstruire la vue quand seules des cases changent
    const bool same = previous.rows.size() == m_sheet.rows.size() && previous.columns.size() == before.size();
    if (!same)
        beginResetModel();
    const bool ours = m_sheet.ours;
    m_sheet = previous;
    m_sheet.ours = ours;
    m_gesture.clear();
    m_cells.reset();
    if (!same)
        endResetModel();
    if (before != m_sheet.columns)
        emit columnsChanged();
    modified(!same);
    return true;
}

bool TableDocument::rename(const QString &name)
{
    const QString wanted = cleanName(name);
    if (wanted.isEmpty() || wanted == this->name())
        return false;
    flush();
    const QString path = QFileInfo(m_path).dir().filePath(wanted + u".ods"_s);
    if (QFileInfo::exists(path) || (m_onDisk && !QFile::rename(m_path, path)))
        return false;
    m_path = path;
    emit pathChanged();
    return true;
}

void TableDocument::exportAs(const QString &format)
{
    const QString wanted = format.toLower();
    const QString suffix = wanted == "pdf"_L1 || wanted == "csv"_L1 ? wanted : u"xlsx"_s;
    flush();
    const QString office = QStandardPaths::findExecutable(u"soffice"_s);
    if (office.isEmpty()) {
        emit exported({}, tr("Il faut LibreOffice pour exporter."));
        return;
    }
    if (!m_onDisk) {
        emit exported({}, tr("Le tableau est encore vide."));
        return;
    }
    // Dans un dossier à part : LibreOffice écraserait un fichier du même nom
    auto *output = new QTemporaryDir;
    auto *process = new QProcess(this);
    const QString base = name();
    const QDir folder = QFileInfo(m_path).dir();
    const auto done = [this, output, process](const QString &file, const QString &error) {
        emit exported(file, error);
        delete output;
        process->deleteLater();
    };
    connect(process, &QProcess::finished, this, [=] {
        const QString made = QDir(output->path()).filePath(base + u'.' + suffix);
        const QString target = freePath(folder, base, suffix);
        // QFile::copy : le dossier temporaire peut être sur un autre disque
        if (QFile::copy(made, target))
            done(QFileInfo(target).fileName(), {});
        else
            done({}, tr("L’export a échoué."));
    });
    connect(process, &QProcess::errorOccurred, this, [=](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done({}, tr("L’export a échoué."));
    });
    QString filter = suffix;
    if (suffix == "csv"_L1)
        filter = u"csv:Text - txt - csv (StarCalc):44,34,76"_s;
    // Son propre profil : un LibreOffice déjà ouvert ferait échouer la demande
    const QString profile = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + u"/office"_s;
    process->start(office, { u"-env:UserInstallation="_s + QUrl::fromLocalFile(profile).toString(),
                             u"--headless"_s, u"--convert-to"_s, filter, u"--outdir"_s, output->path(), m_path });
}

void TableDocument::flush()
{
    if (m_timer.isActive()) {
        m_timer.stop();
        save();
    }
}

void TableDocument::save()
{
    if (!m_dirty || m_path.isEmpty() || readOnly())
        return;
    const QFileInfo info(m_path);
    // Un autre l'a changé depuis : on n'écrase pas son travail
    if (m_onDisk && info.exists() && info.lastModified() != m_written) {
        setState(ChangedElsewhere);
        return;
    }
    // Un fichier venu d'ailleurs peut porter ce que le tableau ne montre pas :
    // son original reste à côté
    if (m_onDisk && !m_sheet.ours && info.exists()) {
        const QString copy = freePath(info.dir(), tr("%1 (original)").arg(name()));
        if (!QFile::copy(m_path, copy)) {
            setState(Failed);
            return;
        }
    }
    QDir().mkpath(info.path());
    if (!Ods::write(m_path, m_sheet, name())) {
        setState(Failed);
        return;
    }
    m_sheet.ours = true;
    m_dirty = false;
    m_written = QFileInfo(m_path).lastModified();
    const bool first = !m_onDisk;
    m_onDisk = true;
    setState(Kept);
    if (first)
        emit pathChanged();
}

void TableDocument::setState(State state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
}

bool TableDocument::numeric(int column) const
{
    if (!m_cells)
        m_cells.emplace(m_sheet.rows);
    bool found = false;
    for (int r = 0; r < count(); ++r) {
        const QString shown = m_cells->shown(r, column);
        if (shown.isEmpty())
            continue;
        if (!Table::number(shown))
            return false;
        found = true;
    }
    return found;
}

QString TableDocument::total(int column) const
{
    if (!numeric(column))
        return {};
    double sum = 0;
    for (int r = 0; r < count(); ++r)
        sum += Table::number(m_cells->shown(r, column)).value_or(0);
    return QString::number(sum, 'g', 12);
}

int TableDocument::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant TableDocument::data(const QModelIndex &index, int role) const
{
    const int row = index.row();
    if (row < 0 || row >= count())
        return {};
    if (role == RawRole)
        return m_sheet.rows.at(row);
    if (role != ShownRole)
        return {};
    if (!m_cells)
        m_cells.emplace(m_sheet.rows);
    QStringList shown;
    for (int c = 0; c < m_sheet.columns.size(); ++c)
        shown.append(m_cells->shown(row, c));
    return shown;
}

QHash<int, QByteArray> TableDocument::roleNames() const
{
    return { { RawRole, "raw" }, { ShownRole, "shown" } };
}
