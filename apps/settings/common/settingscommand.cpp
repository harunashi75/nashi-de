#include "settingscommand.h"

#include <QProcess>
#include <QTimer>

void SettingsCommand::run(QObject *owner, const QString &program, const QStringList &arguments,
                          std::function<void(Result)> finished, int timeout)
{
    auto *process = new QProcess(owner);
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    process->setProcessEnvironment(environment);
    process->setStandardInputFile(QProcess::nullDevice());
    QObject::connect(process, &QProcess::finished, owner, [process, finished](int code, QProcess::ExitStatus status) {
        auto output = process->readAllStandardOutput();
        auto error = process->readAllStandardError();
        process->deleteLater();
        finished({status == QProcess::NormalExit ? code : -1, std::move(output), std::move(error)});
    });
    QObject::connect(process, &QProcess::errorOccurred, owner, [process, finished](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            const auto message = process->errorString().toUtf8();
            process->deleteLater();
            finished({-1, {}, message});
        }
    });
    QTimer::singleShot(timeout, process, [process] {
        if (process->state() != QProcess::NotRunning)
            process->kill();
    });
    process->start(program, arguments);
}
