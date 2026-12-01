#include "appfiltermodel.h"
#include "appscanner.h"
#include <QDateTime>

namespace {

QString searchKey(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D).toCaseFolded();
    QString key;
    key.reserve(decomposed.size());

    for (const QChar character : decomposed) {
        if (character.category() != QChar::Mark_NonSpacing)
            key.append(character);
    }

    return key;
}

} // namespace

AppFilterModel::AppFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setSortRole(AppListModel::LaunchCountRole);
    
    sort(0);
}

QString AppFilterModel::searchText() const
{
    return m_searchText;
}

void AppFilterModel::setSearchText(const QString &text)
{
    if (m_searchText == text)
        return;

    beginFilterChange();

    m_searchText = text;

    endFilterChange(
        QSortFilterProxyModel::Direction::Rows
    );

    emit searchTextChanged();
}

bool AppFilterModel::filterAcceptsRow(
    int sourceRow,
    const QModelIndex &sourceParent
) const
{
    const QString query = searchKey(m_searchText.trimmed());
    if (query.isEmpty())
        return true;

    const QModelIndex index =
        sourceModel()->index(sourceRow, 0, sourceParent);

    const QString name =
        sourceModel()
            ->data(index, AppListModel::NameRole)
            .toString();

    const QString desktopId =
        sourceModel()
            ->data(index, AppListModel::DesktopIdRole)
            .toString();

    const QString category =
        sourceModel()
            ->data(index, AppListModel::CategoryRole)
            .toString();

    return searchKey(name).contains(query)
        || searchKey(category).contains(query)
        || searchKey(desktopId).contains(query);
}

bool AppFilterModel::lessThan(
    const QModelIndex &sourceLeft,
    const QModelIndex &sourceRight
) const
{
    const QString leftName =
        sourceModel()
            ->data(sourceLeft, AppListModel::NameRole)
            .toString();

    const QString rightName =
        sourceModel()
            ->data(sourceRight, AppListModel::NameRole)
            .toString();

    // Pendant une recherche : les noms qui commencent par le texte
    // cherché d'abord (« fi » -> Firefox avant Profils), puis ordre
    // alphabétique.
    const QString query = searchKey(m_searchText.trimmed());

    if (!query.isEmpty())
    {
        const bool leftPrefix =
            searchKey(leftName).startsWith(query);
        const bool rightPrefix =
            searchKey(rightName).startsWith(query);

        if (leftPrefix != rightPrefix)
            return leftPrefix;

        return QString::localeAwareCompare(
            leftName,
            rightName
        ) < 0;
    }

    const int leftCount =
        sourceModel()
            ->data(sourceLeft, AppListModel::LaunchCountRole)
            .toInt();

    const int rightCount =
        sourceModel()
            ->data(sourceRight, AppListModel::LaunchCountRole)
            .toInt();

    // Hors recherche :
    // les applications les plus utilisées passent devant.
    if (leftCount != rightCount)
        return leftCount > rightCount;

    // Même nombre de lancements :
    // on utilise la dernière utilisation.
    const QDateTime leftLastUsed =
        sourceModel()
            ->data(sourceLeft, AppListModel::LastUsedRole)
            .toDateTime();

    const QDateTime rightLastUsed =
        sourceModel()
            ->data(sourceRight, AppListModel::LastUsedRole)
            .toDateTime();

    if (leftLastUsed != rightLastUsed)
        return leftLastUsed > rightLastUsed;

    // Et finalement ordre alphabétique.
    return QString::localeAwareCompare(
        leftName,
        rightName
    ) < 0;
}