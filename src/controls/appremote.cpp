#include "appremote.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QVariantMap>

using namespace Qt::StringLiterals;

AppRemote::AppRemote(QObject *parent)
    : QObject(parent)
{
}

void AppRemote::setPdf(const QString &service, const QString &name, int pages)
{
    m_pdfService = service;
    if (name == m_pdfName && pages == m_pdfPages)
        return;
    m_pdfName = name;
    m_pdfPages = pages;
    emit pdfChanged();
}

void AppRemote::refreshPdf()
{
    const quint64 generation = ++m_generation;
    const auto bus = QDBusConnection::sessionBus();
    const auto request = QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s, u"/org/freedesktop/DBus"_s,
        u"org.freedesktop.DBus"_s, u"ListNames"_s);
    auto *list = new QDBusPendingCallWatcher(bus.asyncCall(request, 1000), this);
    connect(list, &QDBusPendingCallWatcher::finished, this, [this, list, bus, generation] {
        list->deleteLater();
        if (generation != m_generation)
            return;
        QStringList names = list->reply().arguments().value(0).toStringList();
        names.removeIf([](const QString &name) { return !name.startsWith(QLatin1String(PdfService)); });
        if (names.isEmpty()) {
            setPdf({}, {}, 0);
            return;
        }
        names.sort();
        const QString service = names.first();
        auto message = QDBusMessage::createMethodCall(service, QLatin1String(PdfPath),
            u"org.freedesktop.DBus.Properties"_s, u"GetAll"_s);
        message << QLatin1String(PdfInterface);
        auto *query = new QDBusPendingCallWatcher(bus.asyncCall(message, 1000), this);
        connect(query, &QDBusPendingCallWatcher::finished, this, [this, query, service, generation] {
            query->deleteLater();
            if (generation != m_generation)
                return;
            if (query->isError()) {
                setPdf({}, {}, 0);
                return;
            }
            const auto properties = qdbus_cast<QVariantMap>(query->reply().arguments().value(0));
            setPdf(service, properties.value(u"FileName"_s).toString(), properties.value(u"PageCount"_s).toInt());
        });
    });
}

void AppRemote::callPdf(const QString &method, const QVariantList &arguments)
{
    if (m_pdfService.isEmpty())
        return;
    auto message = QDBusMessage::createMethodCall(m_pdfService, QLatin1String(PdfPath),
        QLatin1String(PdfInterface), method);
    message.setArguments(arguments);
    QDBusConnection::sessionBus().asyncCall(message, 2000);
}

void AppRemote::pdfGoToPage(int page)
{
    callPdf(u"GoToPage"_s, { qBound(1, page, qMax(1, m_pdfPages)) });
}

void AppRemote::pdfSearch(const QString &text)
{
    if (!text.trimmed().isEmpty())
        callPdf(u"Search"_s, { text.trimmed() });
}
