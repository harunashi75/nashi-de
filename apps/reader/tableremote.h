#pragma once

#include "tabledocument.h"

#include <QPointer>
#include <QtQml/qqmlregistration.h>

// Publie sur D-Bus (org.nashi.Table) le tableau touché en dernier : la ligne
// du shell y lit les colonnes et les lignes, et lui demande un tri, une
// colonne, un filtre ou un export. La fenêtre du tableau exécute.
class TableRemote : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit TableRemote(QObject *parent = nullptr);

    Q_INVOKABLE void activated(TableDocument *table);

    TableDocument *table() const { return m_table; }
    qlonglong stamp() const { return m_stamp; }

signals:
    // « sort » (numéro de colonne), « column » (nom), « filter » (mot),
    // « export » (format), « undo »
    void asked(TableDocument *table, const QString &verb, const QString &value);

private:
    QPointer<TableDocument> m_table;
    qlonglong m_stamp = 0;
};
