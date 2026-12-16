#include "exportcopy.h"

#include "filenames.h"

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace ExportCopy {

void convert(QObject *parent, const QString &path, const QString &suffix,
             const std::function<void(const QString &, const QString &)> &report)
{
    const QString soffice = QStandardPaths::findExecutable(u"soffice"_s);
    if (soffice.isEmpty()) {
        report({}, QObject::tr("Il faut LibreOffice pour exporter."));
        return;
    }
    // Dans un dossier à part : LibreOffice écraserait un fichier du même nom
    auto *output = new QTemporaryDir;
    auto *process = new QProcess(parent);
    const QString base = QFileInfo(path).completeBaseName();
    const QDir folder = QFileInfo(path).dir();
    const auto done = [output, process, report](const QString &file, const QString &error) {
        report(file, error);
        delete output;
        process->deleteLater();
    };
    QObject::connect(process, &QProcess::finished, parent, [=] {
        const QString made = QDir(output->path()).filePath(base + u'.' + suffix);
        const QString target = Filenames::freePath(folder, base, suffix);
        // QFile::copy : le dossier temporaire peut être sur un autre disque
        if (QFile::copy(made, target))
            done(QFileInfo(target).fileName(), {});
        else
            done({}, QObject::tr("L’export a échoué."));
    });
    QObject::connect(process, &QProcess::errorOccurred, parent, [=](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done({}, QObject::tr("L’export a échoué."));
    });
    QString filter = suffix;
    if (suffix == "csv"_L1)
        filter = u"csv:Text - txt - csv (StarCalc):44,34,76"_s;
    // Son propre profil : un LibreOffice déjà ouvert ferait échouer la demande
    const QString profile = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + u"/export"_s;
    process->start(soffice, { u"-env:UserInstallation="_s + QUrl::fromLocalFile(profile).toString(),
                             u"--headless"_s, u"--convert-to"_s, filter, u"--outdir"_s, output->path(), path });
}

}
