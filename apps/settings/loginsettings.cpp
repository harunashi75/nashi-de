#include "loginsettings.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{
const QString Helper = QStringLiteral(NASHI_LIBEXECDIR "/nashi-login-config");

void runWithPkexec(const QByteArray &request, std::function<void(const QString &)> done)
{
    auto *process = new QProcess(qApp);
    QObject::connect(process, &QProcess::errorOccurred, process, [process, done](QProcess::ProcessError error) {
        // Les autres erreurs arrivent aussi par finished
        if (error != QProcess::FailedToStart)
            return;
        done(process->errorString());
        process->deleteLater();
    });
    QObject::connect(process, &QProcess::finished, process, [process, done](int code, QProcess::ExitStatus status) {
        if (status == QProcess::NormalExit && code == 0) {
            done({});
        } else {
            const QString detail = QString::fromUtf8(process->readAllStandardError()).trimmed();
            // 126 et 127 : pkexec, mot de passe annulé ou refusé
            done(code == 126 || code == 127 || detail.isEmpty()
                     ? QCoreApplication::translate("LoginSettings", "autorisation refusée ou assistant indisponible")
                     : detail);
        }
        process->deleteLater();
    });
    process->start(u"pkexec"_s, { Helper });
    process->write(request);
    process->closeWriteChannel();
}
}

LoginSettings::LoginSettings(QObject *parent)
    : LoginSettings(LoginConfig::systemPaths(), QFileInfo::exists(Helper), runWithPkexec, parent)
{
}

LoginSettings::LoginSettings(const LoginConfig::Paths &paths, bool available, Runner runner, QObject *parent)
    : QObject(parent)
    , m_paths(paths)
    , m_runner(std::move(runner))
    , m_available(available)
{
    load();
}

void LoginSettings::load()
{
    const LoginConfig::Settings read = LoginConfig::read(m_paths);
    m_settings = {
        { u"autologinUser"_s, read.autologinUser },
        { u"autologinSession"_s, read.autologinSession },
        { u"preselectedUser"_s, read.preselectedUser },
        { u"preselectedSession"_s, read.preselectedSession },
        { u"showClock"_s, read.showClock },
        { u"wallpaper"_s, read.wallpaper },
        { u"wallpaperName"_s, read.wallpaperName },
    };
    m_saved = m_settings;
    emit settingsChanged();
}

QVariantList LoginSettings::sessions() const
{
    QVariantList sessions;
    const auto installed = GreeterLogic::readSessions(m_paths.sessionDirectories);
    for (const auto &session : installed)
        sessions.append(QVariantMap { { u"id"_s, session.id }, { u"name"_s, session.name } });
    return sessions;
}

void LoginSettings::set(const QString &key, const QVariant &value)
{
    if (!m_settings.contains(key) || m_settings.value(key) == value)
        return;
    m_settings[key] = value;
    if (key == u"wallpaper"_s) {
        QString path = value.toString();
        if (path.startsWith(u"file://"_s))
            path = QUrl(path).toLocalFile();
        m_settings[key] = path;
        m_settings[u"wallpaperName"_s] = QFileInfo(path).fileName();
    }
    emit settingsChanged();
}

void LoginSettings::revert()
{
    m_settings = m_saved;
    emit settingsChanged();
}

void LoginSettings::apply()
{
    if (m_busy)
        return;

    QJsonObject request;
    for (const QString &key : { u"autologinUser"_s, u"autologinSession"_s, u"preselectedUser"_s,
                                u"preselectedSession"_s, u"showClock"_s })
        request.insert(key, QJsonValue::fromVariant(m_settings.value(key)));

    const QString wallpaper = m_settings.value(u"wallpaper"_s).toString();
    if (wallpaper == m_saved.value(u"wallpaper"_s).toString()) {
        request.insert(u"wallpaper"_s, u"keep"_s);
    } else if (wallpaper.isEmpty()) {
        request.insert(u"wallpaper"_s, u"default"_s);
    } else {
        // Lue ici, avec les droits de l'utilisateur : l'assistant ne
        // reçoit que son contenu
        QFile file(wallpaper);
        if (!file.open(QIODevice::ReadOnly)) {
            emit failed(tr("Écran de connexion : %1.").arg(file.errorString()));
            return;
        }
        request.insert(u"wallpaper"_s, u"set"_s);
        request.insert(u"wallpaperName"_s, QFileInfo(wallpaper).fileName());
        request.insert(u"wallpaperData"_s, QString::fromLatin1(file.readAll().toBase64()));
    }

    m_busy = true;
    emit busyChanged();
    m_runner(QJsonDocument(request).toJson(QJsonDocument::Compact), [this](const QString &error) {
        m_busy = false;
        if (error.isEmpty()) {
            load();
            emit applied();
        } else {
            emit failed(tr("Écran de connexion : %1.").arg(error));
        }
        emit busyChanged();
    });
}
