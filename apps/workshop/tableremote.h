#pragma once

#include "pagedocument.h"
#include "tabledocument.h"

#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Publie sur D-Bus (org.nashi.Table) le tableau ou la page touché en dernier :
// la ligne du shell y lit les colonnes et les lignes d'un tableau, et lui
// demande un tri, une colonne, un filtre ou un export ; d'une page elle
// n'attend que « annule » et l'export. La fenêtre exécute.
class TableRemote : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit TableRemote(QObject *parent = nullptr);

    Q_INVOKABLE void activated(TableDocument *table);
    Q_INVOKABLE void activatedPage(PageDocument *page);

    // La page, si c'est elle qu'on a touchée en dernier
    PageDocument *page() const { return m_lastIsPage ? m_page.data() : nullptr; }
    // Le tableau, si c'est lui
    TableDocument *table() const { return m_lastIsPage && m_page ? nullptr : m_table.data(); }
    qlonglong stamp() const { return m_stamp; }

signals:
    // Ce qui est publié a changé : le bureau le relit
    void Changed();
    // « sort » (numéro de colonne), « column » (nom), « filter » (mot),
    // « export » (format), « undo »
    void asked(TableDocument *table, const QString &verb, const QString &value);
    // « export » (word ou pdf), « undo »
    void pageAsked(PageDocument *page, const QString &verb, const QString &value);

private:
    // Une annonce pour une rafale de changements
    void follow(QObject *document);

    QTimer m_announce;
    QPointer<TableDocument> m_table;
    QPointer<PageDocument> m_page;
    bool m_lastIsPage = false;
    qlonglong m_stamp = 0;
};
