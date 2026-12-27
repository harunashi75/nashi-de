#include "installer.h"

#include "controls/networkcontrol.h"
#include "controls/wifinetworks.h"
#include "installlogic.h"
#include "services/passwordhash.h"
#include "services/xkbregistry.h"
#include "language.h"
#include "translations.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QProcess>
#include <QQmlEngine>
#include <QTemporaryFile>
#include <QTimeZone>

using namespace Qt::StringLiterals;

namespace {

const auto Catalog = u"nashi-install"_s;
const auto LiveMedium = u"/run/archiso/bootmnt"_s;

QString helperPath()
{
    // Pour essayer depuis le dossier de compilation
    const QString path = qEnvironmentVariable("NASHI_INSTALL_RUN");
    return path.isEmpty() ? QStringLiteral(NASHI_INSTALL_RUN) : path;
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// « fr_CA.UTF-8 » → « fr_CA »
QString localeName(const QString &locale)
{
    return locale.section(u'.', 0, 0);
}

// Clé live démontée (copytoram) : le menu de démarrage donne son UUID au
// noyau, archisosearchuuid=…
QString liveDeviceFromCommandLine()
{
    const QString uuid = InstallLogic::liveSearchUuid(QString::fromLocal8Bit(readFile(u"/proc/cmdline"_s)));
    if (uuid.isEmpty())
        return {};
    const QFileInfo link(u"/dev/disk/by-uuid/"_s + uuid);
    return link.exists() ? link.canonicalFilePath() : QString();
}

QVariantList loadTimezones()
{
    static const QStringList areas = { u"Africa"_s, u"America"_s, u"Antarctica"_s, u"Arctic"_s,
        u"Asia"_s, u"Atlantic"_s, u"Australia"_s, u"Europe"_s, u"Indian"_s, u"Pacific"_s };
    QVariantList zones { QVariantMap { { u"id"_s, u"UTC"_s }, { u"label"_s, u"UTC"_s } } };
    const auto ids = QTimeZone::availableTimeZoneIds();
    for (const QByteArray &raw : ids) {
        const QString id = QString::fromLatin1(raw);
        if (!areas.contains(id.section(u'/', 0, 0)) || !id.contains(u'/')
            || !QFileInfo::exists(u"/usr/share/zoneinfo/"_s + id))
            continue;
        QString label = id;
        label.replace(u'_', u' ').replace(u'/', u" / "_s);
        zones.append(QVariantMap { { u"id"_s, id }, { u"label"_s, label } });
    }
    return zones;
}

}

Installer::Installer(QObject *parent)
    : QObject(parent)
{
    m_languages = InstallLogic::parseSupportedLocales(readFile(u"/usr/share/i18n/SUPPORTED"_s));

    // Langue de départ : celle du live si on la connaît, sinon l'anglais
    const QString current = QLocale().name() + u".UTF-8"_s;
    const bool known = std::any_of(m_languages.cbegin(), m_languages.cend(), [&](const QVariant &entry) {
        return entry.toMap().value(u"id"_s).toString() == current;
    });
    m_language = known ? current : u"en_US.UTF-8"_s;

    const auto registry = Nashi::Xkb::load();
    m_layouts = registry.layouts;
    m_variants = registry.variants;
    m_timezones = loadTimezones();

    // Comptes système de l'image copiée (la même que le live), sauf
    // l'utilisateur du live, retiré à l'installation
    m_takenNames = InstallLogic::passwdNames(readFile(u"/etc/passwd"_s));
    m_takenNames.remove(u"nashi"_s);

    m_network = new NetworkControl(this);
    m_wifi = new WifiNetworks(this);

    refreshDisks();
}

QObject *Installer::network() const
{
    return m_network;
}

QObject *Installer::wifi() const
{
    return m_wifi;
}

bool Installer::uefi() const
{
    // NASHI_INSTALL_FIRMWARE=bios : voir l'écran du mode BIOS sur une
    // machine UEFI (essais de l'interface)
    if (qEnvironmentVariable("NASHI_INSTALL_FIRMWARE") == u"bios"_s)
        return false;
    return QFileInfo::exists(u"/sys/firmware/efi"_s);
}

Installer::~Installer()
{
    // Ne pas laisser une installation orpheline si la fenêtre se ferme
    if (m_process && m_process->state() != QProcess::NotRunning)
        m_process->waitForFinished(-1);
}

QString Installer::defaultTimezone() const
{
    const QString system = QString::fromLatin1(QTimeZone::systemTimeZoneId());
    const bool listed = std::any_of(m_timezones.cbegin(), m_timezones.cend(), [&](const QVariant &entry) {
        return entry.toMap().value(u"id"_s).toString() == system;
    });
    return listed ? system : u"UTC"_s;
}

QString Installer::logPath() const
{
    return QDir::temp().filePath(u"nashi-install.log"_s);
}

void Installer::setLanguage(const QString &locale)
{
    if (locale == m_language || locale.isEmpty())
        return;
    m_language = locale;
    QLocale::setDefault(QLocale(localeName(locale)));
    Nashi::reloadTranslations(*QCoreApplication::instance(), Catalog);
    if (QQmlEngine *engine = qmlEngine(this))
        engine->retranslate();
    emit languageChanged();
    // Dans le live, tout Nashi passe dans cette langue dès maintenant
    // (bureau, Airi, Réglages) ; une langue sans catalogue : l'anglais
    if (QFileInfo::exists(u"/run/archiso"_s))
        followInLive(locale);
}

void Installer::followInLive(const QString &locale)
{
    const QString code = QLocale::languageToCode(QLocale(localeName(locale)).language(), QLocale::ISO639Part1);
    const QString language = Nashi::interfaceLanguages().contains(code) ? code : QString();
    if (language == Nashi::interfaceLanguage())
        return;
    // Par Nashi Core, qui l'annonce aux autres programmes ; l'installateur
    // ne suit pas l'annonce (main.cpp) : il garde sa locale (fr_CA)
    Nashi::setLanguage(language);
}

QString Installer::layoutForLanguage(const QString &locale) const
{
    const auto known = [this](const QString &layout) {
        return std::any_of(m_layouts.cbegin(), m_layouts.cend(), [&](const QVariant &entry) {
            return entry.toMap().value(u"id"_s).toString() == layout;
        });
    };
    const QString name = localeName(locale);
    const QString language = name.section(u'_', 0, 0);
    const QString country = name.section(u'_', 1).toLower();

    // Cas où le pays ne suffit pas (le français de Belgique ou de Suisse
    // a sa disposition, l'anglais d'Australie tape en « us »)
    if (name == u"en_GB")
        return u"gb"_s;
    if (language == u"en")
        return u"us"_s;
    if (!country.isEmpty() && known(country))
        return country;
    if (known(language))
        return language;
    return u"us"_s;
}

QVariantList Installer::variants(const QString &layout) const
{
    QVariantList list = m_variants.value(layout);
    list.prepend(Nashi::Xkb::choice({}, tr("Par défaut")));
    return list;
}

void Installer::refreshDisks()
{
    QProcess findmnt;
    findmnt.start(u"findmnt"_s, { u"-no"_s, u"SOURCE"_s, LiveMedium });
    findmnt.waitForFinished(3000);
    QString liveSource = QString::fromLocal8Bit(findmnt.readAllStandardOutput()).trimmed();
    if (liveSource.isEmpty())
        liveSource = liveDeviceFromCommandLine();
    // /dev/mapper/ventoy → /dev/dm-0, comme le KNAME de lsblk
    if (!liveSource.isEmpty() && QFileInfo::exists(liveSource))
        liveSource = QFileInfo(liveSource).canonicalFilePath();

    QProcess lsblk;
    lsblk.start(u"lsblk"_s, { u"-J"_s, u"-b"_s,
        u"-o"_s, u"NAME,KNAME,PATH,TYPE,SIZE,MODEL,TRAN,RM,MOUNTPOINTS,START,PTTYPE,PARTTYPE,FSTYPE,LABEL"_s });
    lsblk.waitForFinished(5000);
    m_disks = InstallLogic::parseDisks(lsblk.readAllStandardOutput(), liveSource);

    // Tailles lisibles dans la langue choisie
    const auto readable = [this](qint64 bytes) { return sizeLabel(double(bytes)); };
    for (QVariant &entry : m_disks) {
        QVariantMap disk = entry.toMap();
        disk.insert(u"sizeLabel"_s, readable(disk.value(u"size"_s).toLongLong()));
        disk.insert(u"freeLabel"_s, readable(disk.value(u"freeBytes"_s).toLongLong()));
        QVariantList partitions = disk.value(u"partitions"_s).toList();
        for (QVariant &value : partitions) {
            QVariantMap partition = value.toMap();
            partition.insert(u"sizeLabel"_s, readable(partition.value(u"size"_s).toLongLong()));
            value = partition;
        }
        disk.insert(u"partitions"_s, partitions);
        entry = disk;
    }
    emit disksChanged();
}

QString Installer::sizeLabel(double bytes) const
{
    return QLocale().formattedDataSize(qint64(bytes), 0, QLocale::DataSizeSIFormat);
}

QVariantList Installer::manualCreate(const QVariantList &rows, int index, double bytes, double diskBytes) const
{
    return InstallLogic::manualCreate(rows, index, qint64(bytes), qint64(diskBytes));
}

QVariantList Installer::manualDelete(const QVariantList &rows, int index, double diskBytes) const
{
    return InstallLogic::manualDelete(rows, index, qint64(diskBytes));
}

QVariantList Installer::manualUse(const QVariantList &rows, int index, const QString &use) const
{
    return InstallLogic::manualUse(rows, index, use);
}

QVariantList Installer::manualFormat(const QVariantList &rows, int index, bool format) const
{
    return InstallLogic::manualFormat(rows, index, format);
}

QStringList Installer::manualUses(const QVariantMap &row) const
{
    return InstallLogic::manualUses(row);
}

QString Installer::manualProblem(const QVariantList &rows) const
{
    const QString code = InstallLogic::manualProblem(rows);
    if (code == u"root")
        return tr("Il me faut une partition « / » pour le système.");
    if (code == u"rootSmall")
        return tr("« / » est trop petite : 20 Go au moins.");
    if (code == u"rootSmallShared")
        return tr("« / » est trop petite : 21 Go au moins, avec mon démarrage.");
    if (code == u"efi")
        return tr("Il me faut aussi une partition EFI, pour démarrer.");
    if (code == u"efiSmall")
        return tr("La partition EFI est trop petite : 1 Go au moins.");
    return {};
}

QVariantList Installer::plannedLayout(const QVariantMap &disk, const QString &mode,
                                      const QString &partition, const QVariantList &rows) const
{
    return InstallLogic::plannedLayout(disk, mode, partition, rows);
}

QVariantList Installer::lostPartitions(const QVariantMap &disk, const QString &mode,
                                       const QString &partition, const QVariantList &rows) const
{
    return InstallLogic::lostPartitions(disk, mode, partition, rows);
}

QString Installer::usernameProblem(const QString &name) const
{
    const QString code = InstallLogic::usernameProblem(name, m_takenNames);
    if (code == u"empty")
        return tr("Choisis un nom d’utilisateur.");
    if (code == u"long")
        return tr("32 caractères au plus.");
    if (code == u"start")
        return tr("Commence par une lettre minuscule.");
    if (code == u"characters")
        return tr("Lettres minuscules sans accent, chiffres, « - » et « _ » seulement.");
    if (code == u"taken")
        return tr("Ce nom est réservé par le système.");
    return {};
}

QString Installer::hostnameProblem(const QString &name) const
{
    const QString code = InstallLogic::hostnameProblem(name);
    if (code == u"empty")
        return tr("Choisis un nom pour l’ordinateur.");
    if (code == u"characters")
        return tr("Lettres minuscules sans accent, chiffres et « - » seulement, sans « - » au début ni à la fin.");
    return {};
}

QString Installer::suggestUsername(const QString &fullName) const
{
    return InstallLogic::suggestUsername(fullName);
}

QString Installer::suggestHostname(const QString &username) const
{
    return InstallLogic::suggestHostname(username);
}

void Installer::start(const QVariantMap &choices)
{
    if (m_running)
        return;

    m_finished = false;
    m_step.clear();
    m_progress = 0;
    m_errorCode.clear();
    m_errorDetail.clear();
    m_warningCode.clear();
    m_pending.clear();

    if (choices.value(u"encrypt"_s).toBool()
        && (choices.value(u"passphrase"_s).toString().isEmpty()
            || choices.value(u"passphrase"_s).toString().contains(u'\n'))) {
        fail(u"config"_s);
        return;
    }

    const QString hash = Nashi::hashPassword(choices.value(u"password"_s).toString());
    if (hash.isEmpty()) {
        fail(u"password"_s);
        return;
    }
    const QByteArray text = InstallLogic::configText(choices, hash);
    if (text.isEmpty()) {
        fail(u"config"_s);
        return;
    }

    // Réglages lisibles par root seulement (et par nous) ; effacés à la fin
    delete m_config;
    m_config = new QTemporaryFile(QDir::temp().filePath(u"nashi-install-XXXXXX.conf"_s), this);
    if (!m_config->open() || m_config->write(text) != text.size() || !m_config->flush()) {
        fail(u"config"_s);
        return;
    }

    QFile::remove(logPath());

    delete m_process;
    m_process = new QProcess(this);
    m_process->setStandardErrorFile(logPath());
    connect(m_process, &QProcess::readyReadStandardOutput, this, &Installer::readOutput);
    connect(m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        readOutput();
        m_running = false;
        delete m_config;
        m_config = nullptr;
        if (!m_finished && m_errorCode.isEmpty()) {
            // pkexec : 126 = autorisation refusée ou fenêtre fermée
            fail(status == QProcess::NormalExit && (code == 126 || code == 127)
                    ? u"auth"_s : u"failed"_s,
                 status == QProcess::NormalExit ? QString::number(code) : QString());
            return;
        }
        emit stateChanged();
    });

    // La phrase secrète du chiffrement passe par l'entrée standard : jamais
    // dans le fichier de réglages ni sur la ligne de commande
    const QByteArray passphrase = choices.value(u"encrypt"_s).toBool()
        ? choices.value(u"passphrase"_s).toString().toUtf8() : QByteArray();
    connect(m_process, &QProcess::started, this, [this, passphrase] {
        if (!passphrase.isEmpty())
            m_process->write(passphrase + '\n');
        m_process->closeWriteChannel();
    });

    m_running = true;
    emit stateChanged();
    m_process->start(u"pkexec"_s, { helperPath(), m_config->fileName() });
}

void Installer::readOutput()
{
    if (!m_process)
        return;
    m_pending += m_process->readAllStandardOutput();
    int newline;
    while ((newline = m_pending.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(m_pending.left(newline));
        m_pending.remove(0, newline + 1);

        const auto event = InstallLogic::parseEvent(line);
        switch (event.type) {
        case InstallLogic::Event::Step:
            m_step = event.step;
            m_progress = 0;
            break;
        case InstallLogic::Event::Progress:
            m_progress = event.progress;
            break;
        case InstallLogic::Event::Warning:
            m_warningCode = event.code;
            break;
        case InstallLogic::Event::Error:
            m_errorCode = event.code;
            m_errorDetail = event.detail;
            break;
        case InstallLogic::Event::Done:
            m_finished = true;
            break;
        case InstallLogic::Event::Unknown:
            continue;
        }
        emit stateChanged();
    }
}

void Installer::fail(const QString &code, const QString &detail)
{
    m_running = false;
    m_errorCode = code;
    m_errorDetail = detail;
    emit stateChanged();
}

void Installer::reboot()
{
    QProcess::startDetached(u"systemctl"_s, { u"reboot"_s });
}
