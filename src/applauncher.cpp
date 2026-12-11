#include "applauncher.h"
#include "services/systemupdate.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>

#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenUrlJob>

#include <QClipboard>
#include <QGuiApplication>
#include <QUrl>
#include <KShell>
#include <KService>

#include <QDebug>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

AppLauncher::AppLauncher(QObject *parent)
    : QObject(parent)
{
}

void AppLauncher::launch(const QString &desktopId)
{
    if (desktopId.isEmpty())
        return;

    const KService::Ptr service =
        KService::serviceByDesktopName(desktopId);

    if (!service)
    {
        qWarning()
            << "Nashi: impossible de trouver l'application :"
            << desktopId;

        return;
    }

    auto *job =
        new KIO::ApplicationLauncherJob(service, this);

    connect(
        job,
        &KJob::result,
        this,
        [this, job, desktopId]()
        {
            if (job->error())
            {
                qWarning()
                    << "Nashi: échec du lancement de"
                    << desktopId
                    << ":"
                    << job->errorText();

                return;
            }

            recordLaunch(desktopId);
        }
    );

    job->start();
}

void AppLauncher::launchFirstAvailable(const QStringList &desktopIds)
{
    for (const QString &id : desktopIds) {
        if (KService::serviceByDesktopName(id)) {
            launch(id);
            return;
        }
    }
    qWarning() << "Nashi: aucune application disponible parmi" << desktopIds;
}

void AppLauncher::recordLaunch(const QString &desktopId)
{
    QSettings settings;

    const QString baseKey =
        QStringLiteral("launcher/usage/%1/")
            .arg(desktopId);

    const int count =
        settings.value(
            baseKey + "launchCount",
            0
        ).toInt();

    settings.setValue(
        baseKey + "launchCount",
        count + 1
    );

    settings.setValue(
        baseKey + "lastUsed",
        QDateTime::currentDateTime()
    );

    emit applicationLaunched(desktopId);
}

int AppLauncher::launchCount(
    const QString &desktopId
) const
{
    if (desktopId.isEmpty())
        return 0;

    QSettings settings;

    const QString key =
        QStringLiteral("launcher/usage/%1/launchCount")
            .arg(desktopId);

    return settings.value(key, 0).toInt();
}

QDateTime AppLauncher::lastUsed(
    const QString &desktopId
) const
{
    if (desktopId.isEmpty())
        return {};

    QSettings settings;

    const QString key =
        QStringLiteral("launcher/usage/%1/lastUsed")
            .arg(desktopId);

    return settings.value(key).toDateTime();
}

void AppLauncher::toggleOverview()
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.kglobalaccel"),
        QStringLiteral("/component/kwin"),
        QStringLiteral("org.kde.kglobalaccel.Component"),
        QStringLiteral("invokeShortcut")
    );

    message << QStringLiteral("Overview");

    QDBusConnection::sessionBus().asyncCall(message);
}

void AppLauncher::openSettings(const QString &page)
{
    const QString desktopId = QStringLiteral("org.nashi.Settings");

    const KService::Ptr service =
        KService::serviceByDesktopName(desktopId);

    if (!service) {
        qWarning() << "Nashi: Nashi Settings introuvable";
        return;
    }

    if (page.isEmpty()) {
        launch(desktopId);
        return;
    }

    // Exec du .desktop, suivi de la page à afficher
    const QString command = service->exec()
        + QStringLiteral(" --page ")
        + KShell::quoteArg(page);

    auto *job = new KIO::CommandLauncherJob(command, this);
    job->setDesktopName(desktopId);
    job->start();

    recordLaunch(desktopId);
}

void AppLauncher::updateSystem()
{
    if (!SystemUpdate::start(QStandardPaths::findExecutable(QStringLiteral("nashi-terminal"))))
        qWarning() << "Nashi: impossible de lancer la mise à jour dans nashi-terminal";
}

void AppLauncher::capture(const QString &mode)
{
    const QString program = QStandardPaths::findExecutable(QStringLiteral("nashi-shot"));
    if (program.isEmpty()) {
        qWarning() << "Nashi: nashi-shot introuvable";
        return;
    }
    // Enregistré sans fenêtre pour tout l'écran ; zone et fenêtre
    // demandent un choix, donc l'application s'ouvre
    QStringList arguments = mode == QStringLiteral("region") ? QStringList { QStringLiteral("-r") }
        : mode == QStringLiteral("window") ? QStringList { QStringLiteral("-u") }
        : QStringList { QStringLiteral("-b"), QStringLiteral("-f") };
    // Laisse la barre se refermer : elle ne doit pas être dans l'image
    QTimer::singleShot(450, this, [program, arguments] { QProcess::startDetached(program, arguments); });
}

void AppLauncher::extractArchive(const QString &path)
{
    const QString program = QStandardPaths::findExecutable(QStringLiteral("nashi-archive"));
    if (program.isEmpty() || path.isEmpty()) {
        qWarning() << "Nashi: nashi-archive introuvable";
        return;
    }
    QProcess::startDetached(program, { QStringLiteral("--extract-here"), path });
}

void AppLauncher::openWelcome()
{
    // Application à part (org.nashi.Welcome), comme GNOME Tour
    const QString desktopId = QStringLiteral("org.nashi.Welcome");
    if (!KService::serviceByDesktopName(desktopId)) {
        qWarning() << "Nashi: Nashi Welcome introuvable, pas d'assistant d'accueil";
        return;
    }

    launch(desktopId);
}

void AppLauncher::openFile(const QString &path)
{
    auto *job = new KIO::OpenUrlJob(QUrl::fromLocalFile(path), this);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void AppLauncher::copyText(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
}

void AppLauncher::showDesktop()
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/KWin"),
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("showDesktop")
    );

    message << true;

    QDBusConnection::sessionBus().asyncCall(message);
}
