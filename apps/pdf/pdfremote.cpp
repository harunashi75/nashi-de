#include "pdfremote.h"

#include <QCoreApplication>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>

namespace {

class PdfAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.PDF")
    Q_PROPERTY(QString FileName READ fileName)
    Q_PROPERTY(int PageCount READ pageCount)
    Q_PROPERTY(int CurrentPage READ currentPage)

public:
    explicit PdfAdaptor(PdfRemote *remote) : QDBusAbstractAdaptor(remote), m_remote(remote) {}

    QString fileName() const { return m_remote->fileName(); }
    int pageCount() const { return m_remote->pageCount(); }
    int currentPage() const { return m_remote->currentPage(); }

public slots:
    void GoToPage(int page) { emit m_remote->goToPageRequested(page); }
    void Search(const QString &text) { emit m_remote->searchRequested(text); }

private:
    PdfRemote *m_remote;
};

}

PdfRemote::PdfRemote(QObject *parent) : QObject(parent)
{
    new PdfAdaptor(this);

    auto bus = QDBusConnection::sessionBus();
    bus.registerObject(QStringLiteral("/org/nashi/PDF"), this, QDBusConnection::ExportAdaptors);
    const QString service = QStringLiteral("org.nashi.PDF");
    // Une deuxième fenêtre prend un nom propre à son processus
    if (!bus.registerService(service))
        bus.registerService(service + QStringLiteral(".instance%1").arg(QCoreApplication::applicationPid()));
}

#include "pdfremote.moc"
