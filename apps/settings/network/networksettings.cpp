#include "networksettings.h"

#include "settingscommand.h"

#include <QFileInfo>
#include <QHostAddress>
#include <QRegularExpression>
#include <QUuid>

#include <optional>

using namespace Qt::StringLiterals;

namespace
{
void nmcli(QObject *context, const QStringList &args,
           std::function<void(SettingsCommand::Result)> done, int seconds = 5)
{
    QStringList command{u"--colors"_s, u"no"_s, u"--wait"_s, QString::number(seconds)};
    command.append(args);
    SettingsCommand::run(context, u"nmcli"_s, command, std::move(done), (seconds + 2) * 1000);
}

QStringList splitRecord(const QString &line)
{
    QStringList record{QString{}};
    bool escaped = false;
    for (QChar character : line) {
        if (escaped) {
            record.last().append(character);
            escaped = false;
        } else if (character == u'\\') {
            escaped = true;
        } else if (character == u':') {
            record.append(QString{});
        } else {
            record.last().append(character);
        }
    }
    if (escaped)
        record.last().append(u'\\');
    return record;
}

bool vpnType(const QString &type)
{
    return type == u"vpn" || type == u"wireguard";
}

bool supportsDns(const QString &type)
{
    return type == u"802-3-ethernet" || type == u"ethernet" || type == u"802-11-wireless"
        || type == u"wifi" || type == u"bridge" || type == u"vlan" || type == u"bond";
}

std::optional<QString> dnsList(const QString &text, QAbstractSocket::NetworkLayerProtocol protocol)
{
    static const QRegularExpression separator(u"[\\s,;]+"_s);
    QStringList values;
    for (const auto &entry : text.split(separator, Qt::SkipEmptyParts)) {
        const QHostAddress address(entry);
        if (address.protocol() != protocol || !address.scopeId().isEmpty())
            return std::nullopt;
        const auto ip = address.toString();
        if (!values.contains(ip))
            values.append(ip);
    }
    return values.join(u',');
}

QString titleForType(const QString &type)
{
    if (type == u"802-3-ethernet" || type == u"ethernet")
        return QObject::tr("Ethernet");
    if (type == u"802-11-wireless" || type == u"wifi")
        return QObject::tr("Wi-Fi");
    if (type == u"wireguard")
        return u"WireGuard"_s;
    if (type == u"vpn")
        return u"VPN"_s;
    return type;
}
}

NetworkSettings::NetworkSettings(QObject *parent)
    : QObject(parent)
{
}

QVariantMap NetworkSettings::connection(const QString &uuid) const
{
    for (const auto &entry : m_connections) {
        const auto map = entry.toMap();
        if (map.value(u"id"_s) == uuid)
            return map;
    }
    return {};
}

void NetworkSettings::refresh()
{
    if (m_reading || m_busy)
        return;
    m_reading = true;
    const auto generation = m_profileRead;
    nmcli(this, {u"-t"_s, u"-e"_s, u"yes"_s, u"-f"_s, u"UUID,NAME,TYPE,DEVICE,STATE"_s,
                 u"connection"_s, u"show"_s}, [this, generation](SettingsCommand::Result result) {
        m_reading = false;
        if (m_busy)
            return;
        if (generation != m_profileRead) {
            refresh();
            return;
        }

        const bool availabilityChanged = m_available != result.ok();
        m_available = result.ok();
        QVariantList connections;
        QVariantList vpns;
        if (m_available) {
            for (const auto &line : QString::fromUtf8(result.output).split(u'\n', Qt::SkipEmptyParts)) {
                const auto fields = splitRecord(line);
                if (fields.size() != 5 || QUuid(fields[0]).isNull() || fields[2] == u"loopback" || fields[3] == u"lo")
                    continue;
                const auto state = fields[4];
                const bool active = !state.isEmpty() && state != u"--" &&
                    (state == u"activated" || state == u"activating" || state == u"deactivating");
                const QVariantMap item{
                    {u"id"_s, fields[0]}, {u"label"_s, fields[1]}, {u"type"_s, titleForType(fields[2])},
                    {u"device"_s, fields[3]}, {u"active"_s, active},
                    {u"transition"_s, active && state != u"activated"},
                    {u"dnsEditable"_s, supportsDns(fields[2])},
                };
                if (active)
                    connections.append(item);
                if (vpnType(fields[2]))
                    vpns.append(item);
            }
        }

        if (availabilityChanged || connections != m_connections || vpns != m_vpns) {
            m_connections = std::move(connections);
            m_vpns = std::move(vpns);
            emit connectionsChanged();
        }
        if (connection(m_selected).isEmpty()) {
            m_selected = m_connections.isEmpty() ? QString{} : m_connections.first().toMap().value(u"id"_s).toString();
            m_details.clear();
            emit detailsChanged();
        }
        readDetails();
    });
}

void NetworkSettings::select(const QString &uuid)
{
    if (m_busy || uuid == m_selected || connection(uuid).isEmpty())
        return;
    m_selected = uuid;
    m_details.clear();
    emit detailsChanged();
    readDetails();
}

void NetworkSettings::readDetails()
{
    const auto generation = ++m_detailsRead;
    if (m_selected.isEmpty())
        return;

    nmcli(this, {u"-t"_s, u"-m"_s, u"multiline"_s, u"-e"_s, u"no"_s, u"-f"_s,
                 u"GENERAL,IP4,IP6,ipv4.dns,ipv4.ignore-auto-dns,ipv4.method,ipv6.dns,ipv6.ignore-auto-dns,ipv6.method"_s,
                 u"connection"_s, u"show"_s, u"uuid"_s, m_selected}, [this, generation](SettingsCommand::Result result) {
        if (m_busy || generation != m_detailsRead)
            return;
        auto data = connection(m_selected);
        if (!result.ok()) {
            data.clear();
        } else {
            QStringList addresses4, addresses6, resolvers;
            for (const auto &line : QString::fromUtf8(result.output).split(u'\n', Qt::SkipEmptyParts)) {
                const auto separator = line.indexOf(u':');
                if (separator < 0)
                    continue;
                const auto key = line.left(separator);
                const auto value = line.mid(separator + 1).trimmed();
                if (value.isEmpty() || value == u"--")
                    continue;
                if (key.startsWith(u"IP4.ADDRESS["))
                    addresses4.append(value);
                else if (key.startsWith(u"IP6.ADDRESS["))
                    addresses6.append(value);
                else if (key.startsWith(u"IP4.DNS[") || key.startsWith(u"IP6.DNS["))
                    resolvers.append(value);
                else if (key == u"IP4.GATEWAY" || key == u"IP6.GATEWAY" || key.startsWith(u"ipv4.") || key.startsWith(u"ipv6."))
                    data.insert(key, value);
            }
            data.insert(u"ipv4"_s, addresses4.join(u" · "_s));
            data.insert(u"ipv6"_s, addresses6.join(u" · "_s));
            data.insert(u"dns"_s, resolvers.join(u" · "_s));
        }
        if (data != m_details) {
            m_details = std::move(data);
            emit detailsChanged();
        }
    });
}

void NetworkSettings::changeVpn(const QString &uuid, bool connect)
{
    if (m_busy)
        return;
    bool allowed = false;
    for (const auto &vpn : m_vpns) {
        const auto profile = vpn.toMap();
        if (profile.value(u"id"_s) == uuid && profile.value(u"active"_s).toBool() != connect) {
            allowed = true;
            break;
        }
    }
    if (!allowed)
        return;

    setBusy(true);
    nmcli(this, {u"connection"_s, connect ? u"up"_s : u"down"_s, u"uuid"_s, uuid},
          [this, connect](SettingsCommand::Result result) {
        setBusy(false);
        refresh();
        if (!result.ok()) {
            emit failed(connect ? tr("La connexion VPN a échoué. Vérifiez le profil et ses identifiants.")
                                : tr("Impossible de déconnecter le VPN."));
        }
    }, 45);
}

void NetworkSettings::importVpn(const QUrl &file)
{
    if (m_busy || !m_available || !file.isLocalFile())
        return;
    const QFileInfo info(file.toLocalFile());
    const auto suffix = info.suffix().toLower();
    if (!info.isFile() || !info.isReadable() || (suffix != u"ovpn" && suffix != u"conf")) {
        emit failed(tr("Choisissez un profil OpenVPN (.ovpn) ou WireGuard (.conf) lisible."));
        return;
    }

    setBusy(true);
    const auto type = suffix == u"ovpn" ? u"openvpn"_s : u"wireguard"_s;
    nmcli(this, {u"connection"_s, u"import"_s, u"type"_s, type, u"file"_s, info.absoluteFilePath()},
          [this](SettingsCommand::Result result) {
        setBusy(false);
        refresh();
        if (!result.ok())
            emit failed(tr("Impossible d’importer le profil. Vérifiez le fichier et le module VPN de NetworkManager."));
    }, 15);
}

void NetworkSettings::saveDns(const QString &uuid, bool auto4, const QString &dns4,
                             bool auto6, const QString &dns6)
{
    const auto profile = connection(uuid);
    if (m_busy || profile.isEmpty() || m_details.isEmpty() || uuid != m_selected || !profile.value(u"dnsEditable"_s).toBool())
        return;
    const bool enabled4 = m_details.value(u"ipv4.method"_s).toString() != u"disabled";
    const auto method6 = m_details.value(u"ipv6.method"_s).toString();
    const bool enabled6 = method6 != u"disabled" && method6 != u"ignore";
    const auto ipv4 = enabled4 && dns4 == m_details.value(u"ipv4.dns"_s).toString()
        ? std::optional{dns4} : dnsList(enabled4 ? dns4 : QString{}, QAbstractSocket::IPv4Protocol);
    const auto ipv6 = enabled6 && dns6 == m_details.value(u"ipv6.dns"_s).toString()
        ? std::optional{dns6} : dnsList(enabled6 ? dns6 : QString{}, QAbstractSocket::IPv6Protocol);
    if (!ipv4 || !ipv6) {
        emit failed(tr("Saisissez des adresses DNS IPv4 et IPv6 valides dans les champs correspondants."));
        return;
    }

    const auto device = profile.value(u"device"_s).toString();
    QStringList args{u"connection"_s, u"modify"_s, u"uuid"_s, uuid};
    if (enabled4)
        args.append({u"ipv4.ignore-auto-dns"_s, auto4 ? u"no"_s : u"yes"_s, u"ipv4.dns"_s, *ipv4});
    if (enabled6)
        args.append({u"ipv6.ignore-auto-dns"_s, auto6 ? u"no"_s : u"yes"_s, u"ipv6.dns"_s, *ipv6});
    if (args.size() == 4)
        return;

    setBusy(true);
    nmcli(this, args, [this, device](SettingsCommand::Result result) {
        if (!result.ok()) {
            setBusy(false);
            refresh();
            emit failed(tr("Impossible d’enregistrer les serveurs DNS."));
            return;
        }

        nmcli(this, {u"device"_s, u"reapply"_s, device}, [this](SettingsCommand::Result applied) {
            setBusy(false);
            refresh();
            if (!applied.ok())
                emit notice(tr("Serveurs DNS enregistrés. Ils seront utilisés à la prochaine connexion."));
            else
                emit notice(tr("Serveurs DNS appliqués."));
        }, 12);
    }, 12);
}

void NetworkSettings::setBusy(bool busy)
{
    m_busy = busy;
    if (busy) {
        ++m_detailsRead;
        ++m_profileRead;
    }
    emit busyChanged();
}
