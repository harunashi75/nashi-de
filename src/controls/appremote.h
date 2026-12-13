#pragma once

#include <QObject>
#include <QString>

// Pilote la page (PDF) ouverte dans le Lecteur, pour les demandes de la barre
// (« page 3 », « cherche budget dans le rapport »). Le Lecteur publie org.nashi.PDF sur
// D-Bus ; s'il y en a plusieurs d'ouverts, on s'adresse au premier.
class AppRemote : public QObject
{
    Q_OBJECT
    // Document ouvert (nom du fichier), vide s'il n'y a pas de PDF ouvert
    Q_PROPERTY(QString pdfName READ pdfName NOTIFY pdfChanged)
    Q_PROPERTY(int pdfPages READ pdfPages NOTIFY pdfChanged)

public:
    explicit AppRemote(QObject *parent = nullptr);

    QString pdfName() const { return m_pdfName; }
    int pdfPages() const { return m_pdfPages; }

    // Cherche une page ouverte dans le Lecteur ; le résultat arrive par pdfChanged
    Q_INVOKABLE void refreshPdf();
    // Page de 1 à pdfPages
    Q_INVOKABLE void pdfGoToPage(int page);
    Q_INVOKABLE void pdfSearch(const QString &text);

    static constexpr auto PdfService = "org.nashi.PDF";
    static constexpr auto PdfPath = "/org/nashi/PDF";
    static constexpr auto PdfInterface = "org.nashi.PDF";

signals:
    void pdfChanged();

private:
    void setPdf(const QString &service, const QString &name, int pages);
    void callPdf(const QString &method, const QVariantList &arguments);

    QString m_pdfService;
    QString m_pdfName;
    int m_pdfPages = 0;
    quint64 m_generation = 0;
};
