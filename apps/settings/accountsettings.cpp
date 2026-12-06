#include "accountsettings.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QRegularExpression>
#include <QStandardPaths>

#include <crypt.h>
#include <unistd.h>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
const QString ManagerPath = u"/org/freedesktop/Accounts"_s;
const QString ManagerInterface = u"org.freedesktop.Accounts"_s;
const QString UserInterface = u"org.freedesktop.Accounts.User"_s;
const QString PropertiesInterface = u"org.freedesktop.DBus.Properties"_s;

// La fenêtre de polkit peut rester ouverte longtemps
constexpr int CallTimeout = 10 * 60 * 1000;
constexpr int PictureSize = 256;
}

AccountSettings::AccountSettings(QObject *parent)
    : AccountSettings(QDBusConnection::systemBus(), u"org.freedesktop.Accounts"_s, ::getuid(), parent)
{
}

AccountSettings::AccountSettings(const QDBusConnection &bus, const QString &service, uint currentUid, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_service(service)
    , m_currentUid(currentUid)
{
    m_bus.connect(m_service, ManagerPath, ManagerInterface, u"UserAdded"_s, this, SLOT(reload()));
    m_bus.connect(m_service, ManagerPath, ManagerInterface, u"UserDeleted"_s, this, SLOT(reload()));
    reload();
}

QVariantMap AccountSettings::currentUser() const
{
    for (const QVariant &user : m_users) {
        if (user.toMap().value(u"current"_s).toBool())
            return user.toMap();
    }
    return {};
}

void AccountSettings::reload()
{
    auto list = QDBusMessage::createMethodCall(m_service, ManagerPath, ManagerInterface, u"ListCachedUsers"_s);
    const QDBusReply<QList<QDBusObjectPath>> reply = m_bus.call(list);
    m_available = reply.isValid();

    QList<QDBusObjectPath> paths = reply.isValid() ? reply.value() : QList<QDBusObjectPath>{};

    // Le compte de la session peut manquer à la liste (jamais connecté
    // par un gestionnaire qui prévient le service) : le demander à part
    auto find = QDBusMessage::createMethodCall(m_service, ManagerPath, ManagerInterface, u"FindUserById"_s);
    find << qint64(m_currentUid);
    const QDBusReply<QDBusObjectPath> own = m_bus.call(find);
    if (own.isValid() && !paths.contains(own.value()))
        paths.prepend(own.value());

    QVariantList current;
    QVariantList others;
    for (const QDBusObjectPath &path : std::as_const(paths)) {
        const QVariantMap user = readUser(path.path());
        if (user.isEmpty())
            continue;
        watchUser(path.path());
        (user.value(u"current"_s).toBool() ? current : others).append(user);
    }

    // Le compte de la session, puis les autres par ordre alphabétique
    const auto shownName = [](const QVariant &user) {
        const QVariantMap map = user.toMap();
        const QString real = map.value(u"realName"_s).toString();
        return real.isEmpty() ? map.value(u"userName"_s).toString() : real;
    };
    std::sort(others.begin(), others.end(), [&](const QVariant &a, const QVariant &b) {
        return shownName(a).localeAwareCompare(shownName(b)) < 0;
    });

    m_users = current + others;
    emit usersChanged();
}

QVariantMap AccountSettings::readUser(const QString &path) const
{
    auto get = QDBusMessage::createMethodCall(m_service, path, PropertiesInterface, u"GetAll"_s);
    get << UserInterface;
    const QDBusReply<QVariantMap> reply = m_bus.call(get);
    if (!reply.isValid())
        return {};

    const QVariantMap properties = reply.value();
    if (properties.value(u"SystemAccount"_s).toBool())
        return {};

    const uint uid = properties.value(u"Uid"_s).toUInt();
    QString icon = properties.value(u"IconFile"_s).toString();
    // Le service donne un chemin même quand le fichier n'existe pas
    if (!icon.isEmpty() && !QFileInfo(icon).isFile())
        icon.clear();

    return {
        { u"path"_s, path },
        { u"uid"_s, uid },
        { u"userName"_s, properties.value(u"UserName"_s).toString() },
        { u"realName"_s, properties.value(u"RealName"_s).toString() },
        { u"iconFile"_s, icon.isEmpty() ? QString() : QUrl::fromLocalFile(icon).toString() },
        { u"admin"_s, properties.value(u"AccountType"_s).toInt() == 1 },
        { u"locked"_s, properties.value(u"Locked"_s).toBool() },
        { u"current"_s, uid == m_currentUid },
    };
}

void AccountSettings::watchUser(const QString &path)
{
    if (m_watched.contains(path))
        return;
    m_watched.append(path);
    m_bus.connect(m_service, path, UserInterface, u"Changed"_s, this, SLOT(reload()));
}

void AccountSettings::call(const QString &path, const QString &interface, const QString &method,
                           const QVariantList &args, const QString &action,
                           std::function<void(const QDBusMessage &)> then)
{
    auto message = QDBusMessage::createMethodCall(m_service, path, interface, method);
    message.setArguments(args);
    // Laisse polkit demander le mot de passe d'un administrateur
    message.setInteractiveAuthorizationAllowed(true);

    ++m_pending;
    emit busyChanged();

    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, CallTimeout), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, action, then](QDBusPendingCallWatcher *) {
        watcher->deleteLater();
        const QDBusMessage reply = watcher->reply();
        --m_pending;
        if (reply.type() == QDBusMessage::ErrorMessage) {
            emit failed(errorText(action, reply.errorName(), reply.errorMessage()));
        } else if (then) {
            then(reply);
        } else {
            reload();
            emit done(action);
        }
        emit busyChanged();
    });
}

QString AccountSettings::errorText(const QString &action, const QString &dbusError, const QString &detail)
{
    if (dbusError.endsWith(u".PermissionDenied"_s) || dbusError.endsWith(u".AccessDenied"_s)
        || dbusError.endsWith(u".InteractiveAuthorizationRequired"_s))
        return tr("Autorisation refusée : il faut le mot de passe d’un administrateur.");
    if (dbusError.endsWith(u".UserExists"_s))
        return tr("Ce nom d’utilisateur est déjà pris.");
    if (dbusError.endsWith(u".UserDoesNotExist"_s))
        return tr("Ce compte n’existe plus.");
    if (dbusError == u"org.freedesktop.DBus.Error.ServiceUnknown"_s
        || dbusError == u"org.freedesktop.DBus.Error.NoReply"_s)
        return tr("Le service des comptes (AccountsService) ne répond pas.");

    // Phrases entières, avec ou sans détail : « Impossible de … : détail »
    const QMap<QString, std::pair<QString, QString>> what = {
        { u"realName"_s, { tr("Impossible de changer le nom."), tr("Impossible de changer le nom : %1") } },
        { u"password"_s, { tr("Impossible de changer le mot de passe."), tr("Impossible de changer le mot de passe : %1") } },
        { u"admin"_s, { tr("Impossible de changer le type de compte."), tr("Impossible de changer le type de compte : %1") } },
        { u"picture"_s, { tr("Impossible de changer la photo."), tr("Impossible de changer la photo : %1") } },
        { u"create"_s, { tr("Impossible de créer le compte."), tr("Impossible de créer le compte : %1") } },
        { u"delete"_s, { tr("Impossible de supprimer le compte."), tr("Impossible de supprimer le compte : %1") } },
    };
    const auto message = what.value(action, { tr("Échec."), tr("Échec : %1") });
    return detail.isEmpty() ? message.first : message.second.arg(detail);
}

void AccountSettings::setRealName(const QString &path, const QString &realName)
{
    call(path, UserInterface, u"SetRealName"_s, { realName.trimmed() }, u"realName"_s);
}

void AccountSettings::setPassword(const QString &path, const QString &password)
{
    const QString hash = hashPassword(password);
    if (hash.isEmpty()) {
        emit failed(tr("Impossible de chiffrer le mot de passe."));
        return;
    }
    call(path, UserInterface, u"SetPassword"_s, { hash, QString() }, u"password"_s);
}

void AccountSettings::setAdmin(const QString &path, bool admin)
{
    call(path, UserInterface, u"SetAccountType"_s, { admin ? 1 : 0 }, u"admin"_s);
}

void AccountSettings::setPicture(const QString &path, const QUrl &image)
{
    QImage picture(image.isLocalFile() ? image.toLocalFile() : image.toString());
    if (picture.isNull()) {
        emit failed(tr("Impossible de lire cette image."));
        return;
    }

    // Carré centré, comme les photos de profil affichées en rond
    const int side = std::min(picture.width(), picture.height());
    picture = picture.copy((picture.width() - side) / 2, (picture.height() - side) / 2, side, side);
    if (side > PictureSize)
        picture = picture.scaled(PictureSize, PictureSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    // Le service copie le fichier : un emplacement à soi suffit
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    const QString file = dir + u"/account-picture-"_s + QString::number(qHash(path)) + u".png"_s;
    if (!picture.save(file, "PNG")) {
        emit failed(tr("Impossible de préparer la photo."));
        return;
    }
    call(path, UserInterface, u"SetIconFile"_s, { file }, u"picture"_s);
}

void AccountSettings::createUser(const QString &userName, const QString &realName,
                                 const QString &password, bool admin)
{
    const QString problem = checkUserName(userName);
    if (!problem.isEmpty()) {
        emit failed(problem);
        return;
    }
    const QString hash = hashPassword(password);
    if (hash.isEmpty()) {
        emit failed(tr("Impossible de chiffrer le mot de passe."));
        return;
    }

    call(ManagerPath, ManagerInterface, u"CreateUser"_s, { userName, realName.trimmed(), admin ? 1 : 0 }, u"create"_s,
         [this, hash](const QDBusMessage &reply) {
             // Sans mot de passe, le nouveau compte ne pourrait pas se connecter
             const auto created = reply.arguments().value(0).value<QDBusObjectPath>();
             call(created.path(), UserInterface, u"SetPassword"_s, { hash, QString() }, u"create"_s);
         });
}

void AccountSettings::deleteUser(const QString &path, bool removeFiles)
{
    for (const QVariant &entry : std::as_const(m_users)) {
        const QVariantMap user = entry.toMap();
        if (user.value(u"path"_s).toString() != path)
            continue;
        if (user.value(u"current"_s).toBool()) {
            emit failed(tr("Le compte de la session ne peut pas être supprimé."));
            return;
        }
        call(ManagerPath, ManagerInterface, u"DeleteUser"_s,
             { qint64(user.value(u"uid"_s).toUInt()), removeFiles }, u"delete"_s);
        return;
    }
    emit failed(errorText(u"delete"_s, u".UserDoesNotExist"_s, {}));
}

QString AccountSettings::checkUserName(const QString &userName)
{
    if (userName.isEmpty())
        return tr("Choisissez un nom d’utilisateur.");
    if (userName.size() > 32)
        return tr("32 caractères au plus.");
    if (!userName.at(0).isLower() || userName.at(0).unicode() > 'z')
        return tr("Commencez par une lettre minuscule.");
    static const QRegularExpression allowed(u"^[a-z][a-z0-9_-]*$"_s);
    if (!allowed.match(userName).hasMatch())
        return tr("Lettres minuscules sans accent, chiffres, « - » et « _ » seulement.");
    return {};
}

QString AccountSettings::suggestUserName(const QString &realName)
{
    // Premier mot, sans accents ni signes
    const QString first = realName.trimmed().section(u' ', 0, 0);
    QString name;
    for (const QChar c : first.normalized(QString::NormalizationForm_D).toLower()) {
        if ((c >= u'a' && c <= u'z') || (c >= u'0' && c <= u'9') || c == u'-' || c == u'_')
            name.append(c);
    }
    while (!name.isEmpty() && !name.at(0).isLetter())
        name.remove(0, 1);
    return name.left(32);
}

QString AccountSettings::hashPassword(const QString &password)
{
    if (password.isEmpty())
        return {};

    // Préfixe et sel choisis par libxcrypt (yescrypt sur Arch)
    char salt[CRYPT_GENSALT_OUTPUT_SIZE];
    if (!crypt_gensalt_rn(nullptr, 0, nullptr, 0, salt, sizeof salt))
        return {};

    auto data = std::make_unique<crypt_data>();
    const QByteArray phrase = password.toUtf8();
    const char *hash = crypt_r(phrase.constData(), salt, data.get());
    if (!hash || hash[0] == '*')
        return {};
    return QString::fromLatin1(hash);
}
