#include "greeter.h"
#include "greetdclient.h"

#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

Greeter::Greeter(const Options &options, QObject *parent)
    : QObject(parent)
    , m_options(options)
{
    QFile passwd(options.passwdPath);
    if (passwd.open(QIODevice::ReadOnly))
        m_users = GreeterLogic::parseUsers(passwd.readAll());
    m_sessions = GreeterLogic::readSessions(options.sessionDirectories);
    if (!options.configDirectory.isEmpty())
        m_settings = LoginConfig::read({ options.configDirectory, options.passwdPath, options.sessionDirectories, {} });

    if (options.socketPath.isEmpty())
        return;

    m_client = std::make_unique<GreetdClient>(options.socketPath);
    connect(m_client.get(), &GreetdClient::message, this, &Greeter::setError);
    connect(m_client.get(), &GreetdClient::started, this, [this] {
        remember();
        emit started();
    });
    connect(m_client.get(), &GreetdClient::failed, this,
        [this](bool wrongPassword, const QString &detail) {
            setBusy(false);
            setError(wrongPassword ? tr("Mot de passe incorrect")
                                   : tr("Connexion impossible : %1").arg(detail));
            emit rejected();
        });
}

Greeter::~Greeter() = default;

QStringList Greeter::userNames() const
{
    QStringList names;
    for (const auto &user : m_users)
        names << user.name;
    return names;
}

QStringList Greeter::sessionNames() const
{
    QStringList names;
    for (const auto &session : m_sessions)
        names << session.name;
    return names;
}

int Greeter::lastUser() const
{
    const QString login = !m_settings.preselectedUser.isEmpty() ? m_settings.preselectedUser
        : QSettings(m_options.statePath, QSettings::IniFormat).value(u"user"_s).toString();
    const auto found = std::find_if(m_users.begin(), m_users.end(),
        [&](const auto &user) { return user.login == login; });
    return found == m_users.end() ? 0 : int(found - m_users.begin());
}

int Greeter::lastSession() const
{
    const QString id = !m_settings.preselectedSession.isEmpty() ? m_settings.preselectedSession
        : QSettings(m_options.statePath, QSettings::IniFormat).value(u"session"_s).toString();
    const auto found = std::find_if(m_sessions.begin(), m_sessions.end(),
        [&](const auto &session) { return session.id == id; });
    return found == m_sessions.end() ? 0 : int(found - m_sessions.begin());
}

QUrl Greeter::wallpaper() const
{
    return m_settings.wallpaper.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_settings.wallpaper);
}

void Greeter::login(int user, int session, const QString &password)
{
    if (m_busy)
        return;
    if (user < 0 || user >= m_users.size()) {
        setError(tr("Aucun compte à proposer"));
        return;
    }
    if (session < 0 || session >= m_sessions.size()) {
        setError(tr("Aucune session installée"));
        return;
    }

    setError({});
    setBusy(true);
    m_pendingUser = m_users[user].login;
    m_pendingSession = m_sessions[session].id;

    if (!m_client) {
        QTimer::singleShot(400, this, [this, password] {
            setBusy(false);
            if (password == u"nashi"_s) {
                emit started();
            } else {
                setError(tr("Mot de passe incorrect"));
                emit rejected();
            }
        });
        return;
    }

    m_client->login(m_pendingUser, password,
        GreeterLogic::shellQuoted(m_sessions[session].command),
        GreeterLogic::sessionEnvironment(m_sessions[session]));
}

void Greeter::power(const QString &action)
{
    static const QStringList actions { u"suspend"_s, u"reboot"_s, u"poweroff"_s };
    if (!actions.contains(action))
        return;
    if (demo()) {
        setError(tr("Aperçu : l’ordinateur reste allumé"));
        return;
    }
    // La session de l'écran de connexion est active : logind l'autorise
    if (!QProcess::startDetached(u"systemctl"_s, { action }))
        setError(tr("Action impossible"));
}

void Greeter::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void Greeter::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    emit errorChanged();
}

void Greeter::remember()
{
    QSettings state(m_options.statePath, QSettings::IniFormat);
    state.setValue(u"user"_s, m_pendingUser);
    state.setValue(u"session"_s, m_pendingSession);
}
