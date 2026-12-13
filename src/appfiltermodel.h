#pragma once

#include <QSortFilterProxyModel>
#include <QString>

class AppFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY(
        QString searchText
        READ searchText
        WRITE setSearchText
        NOTIFY searchTextChanged
    )

public:
    explicit AppFilterModel(QObject *parent = nullptr);

    QString searchText() const;
    void setSearchText(const QString &text);

signals:
    void searchTextChanged();

protected:
    bool filterAcceptsRow(
        int sourceRow,
        const QModelIndex &sourceParent
    ) const override;

    bool lessThan(
        const QModelIndex &sourceLeft,
        const QModelIndex &sourceRight
    ) const override;

private:
    QString m_searchText;
};
