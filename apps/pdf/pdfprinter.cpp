#include "pdfprinter.h"

#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>

namespace {
QString lpstat(const QString &option)
{
    QProcess process;
    auto environment = QProcessEnvironment::systemEnvironment();
    // La ligne de l'imprimante par défaut est traduite sinon
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process.setProcessEnvironment(environment);
    process.start(QStringLiteral("lpstat"), { option });
    if (!process.waitForFinished(3000) || process.exitCode() != 0)
        return {};
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}
}

void PdfPrinter::refresh()
{
    m_printers = lpstat(QStringLiteral("-e")).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    const QString line = lpstat(QStringLiteral("-d"));
    const QString name = line.section(QLatin1String(": "), 1).trimmed();
    m_default = m_printers.contains(name) ? name : m_printers.value(0);
    emit printersChanged();
}

bool PdfPrinter::validRange(const QString &range)
{
    static const QRegularExpression expression(
        QStringLiteral("^([1-9]\\d*(-[1-9]\\d*)?(,[1-9]\\d*(-[1-9]\\d*)?)*)?$"));
    return expression.match(range).hasMatch();
}

void PdfPrinter::print(const QString &printer, const QUrl &file, int copies, const QString &range)
{
    if (!m_printers.contains(printer) || !file.isLocalFile() || !validRange(range)) {
        emit finished(false, QStringLiteral("Impression impossible."));
        return;
    }
    QStringList arguments { QStringLiteral("-d"), printer,
        QStringLiteral("-n"), QString::number(qBound(1, copies, 99)),
        QStringLiteral("-o"), QStringLiteral("collate=true") };
    if (!range.isEmpty())
        arguments << QStringLiteral("-P") << range;
    arguments << QStringLiteral("--") << file.toLocalFile();

    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) {
        const bool success = status == QProcess::NormalExit && code == 0;
        emit finished(success, success ? QStringLiteral("Document envoyé à l’imprimante.")
            : QString::fromUtf8(process->readAllStandardError()).trimmed());
        process->deleteLater();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        // Les autres erreurs sont suivies de finished()
        if (error != QProcess::FailedToStart)
            return;
        emit finished(false, QStringLiteral("La commande « lp » de CUPS est introuvable."));
        process->deleteLater();
    });
    process->start(QStringLiteral("lp"), arguments);
}
