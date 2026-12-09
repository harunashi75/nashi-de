#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Publie Nashi PDF sur D-Bus (org.nashi.PDF) : la barre « Demande » du
// shell y lit le document ouvert et lui demande une page ou une recherche.
// Le QML décrit l'état et exécute les demandes.
class PdfRemote : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Vide tant qu'aucun document n'est ouvert
    Q_PROPERTY(QString fileName MEMBER m_fileName NOTIFY changed)
    Q_PROPERTY(int pageCount MEMBER m_pageCount NOTIFY changed)
    // De 1 à pageCount
    Q_PROPERTY(int currentPage MEMBER m_currentPage NOTIFY changed)

public:
    explicit PdfRemote(QObject *parent = nullptr);

    QString fileName() const { return m_fileName; }
    int pageCount() const { return m_pageCount; }
    int currentPage() const { return m_currentPage; }

signals:
    void changed();
    // Page de 1 à pageCount
    void goToPageRequested(int page);
    void searchRequested(const QString &text);

private:
    QString m_fileName;
    int m_pageCount = 0;
    int m_currentPage = 0;
};
