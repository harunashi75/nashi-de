#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// Impression par CUPS : lpstat liste les imprimantes, lp reçoit le
// fichier PDF tel quel (CUPS sait le mettre en page).
class PdfPrinter : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QStringList printers READ printers NOTIFY printersChanged)
    Q_PROPERTY(QString defaultPrinter READ defaultPrinter NOTIFY printersChanged)

public:
    using QObject::QObject;

    QStringList printers() const { return m_printers; }
    QString defaultPrinter() const { return m_default; }

    Q_INVOKABLE void refresh();
    // « 1-3,5 » ; vide : tout le document
    Q_INVOKABLE static bool validRange(const QString &range);
    Q_INVOKABLE void print(const QString &printer, const QUrl &file, int copies, const QString &range);

signals:
    void printersChanged();
    void finished(bool success, const QString &message);

private:
    QStringList m_printers;
    QString m_default;
};
