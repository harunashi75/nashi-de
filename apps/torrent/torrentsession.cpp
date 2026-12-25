#include "torrentsession.h"

#include <QDesktopServices>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QLocale>
#include <QSaveFile>

#include <libtorrent/add_torrent_params.hpp>
#include <libtorrent/alert_types.hpp>
#include <libtorrent/load_torrent.hpp>
#include <libtorrent/magnet_uri.hpp>
#include <libtorrent/read_resume_data.hpp>
#include <libtorrent/session_params.hpp>
#include <libtorrent/torrent_info.hpp>
#include <libtorrent/torrent_status.hpp>
#include <libtorrent/write_resume_data.hpp>

#include <algorithm>
#include <sstream>

using namespace Qt::StringLiterals;

namespace {

QString hashName(const lt::add_torrent_params &params)
{
    const lt::info_hash_t hashes = params.ti ? params.ti->info_hashes() : params.info_hashes;
    std::ostringstream hex;
    hex << hashes.get_best();
    return QString::fromStdString(hex.str());
}

// Lien magnet, ou fichier .torrent désigné par un chemin ou une URL
bool parse(const QString &source, lt::add_torrent_params &params, QString *error)
{
    const QString text = source.trimmed();
    if (text.startsWith(u"magnet:"_s, Qt::CaseInsensitive)) {
        lt::error_code code;
        params = lt::parse_magnet_uri(text.toStdString(), code);
        if (code) {
            *error = TorrentSession::tr("Lien magnet invalide");
            return false;
        }
        return true;
    }
    const QString path = text.startsWith(u"file:"_s) ? QUrl(text).toLocalFile() : text;
    if (!path.endsWith(u".torrent"_s, Qt::CaseInsensitive) || !QFileInfo(path).isFile()) {
        *error = TorrentSession::tr("Ni un lien magnet, ni un fichier .torrent");
        return false;
    }
    try {
        params = lt::load_torrent_file(QFile::encodeName(path).toStdString());
    } catch (const std::exception &) {
        *error = TorrentSession::tr("Fichier .torrent illisible");
        return false;
    }
    return true;
}

void writeFile(const QString &path, const std::vector<char> &data)
{
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data.data(), qint64(data.size()));
        file.commit();
    }
}

}

TorrentStage::TorrentStage(int stage, QAbstractItemModel *source, QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_stage(stage)
{
    setSourceModel(source);
    sort(0);
}

bool TorrentStage::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    return sourceModel()->index(row, 0, parent).data(TorrentSession::StageRole).toInt() == m_stage;
}

bool TorrentStage::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (m_stage == TorrentSession::Arrived) {
        const QDateTime a = left.data(TorrentSession::FinishedAtRole).toDateTime();
        const QDateTime b = right.data(TorrentSession::FinishedAtRole).toDateTime();
        if (a != b)
            return a > b;
    }
    return left.row() < right.row();
}

TorrentSession::Stage TorrentSession::stage(const Item &item)
{
    if (item.state == u"error"_s)
        return Underway;
    if (item.finished)
        return Arrived;
    return item.state == u"paused"_s ? Waiting : Underway;
}

TorrentSession::TorrentSession(const Options &options, QObject *parent)
    : QAbstractListModel(parent)
    , m_stateDir(options.stateDir)
    , m_savePath(options.savePath)
{
    lt::settings_pack settings;
    settings.set_int(lt::settings_pack::alert_mask,
        lt::alert_category::status | lt::alert_category::error | lt::alert_category::storage);
    settings.set_str(lt::settings_pack::listen_interfaces, options.listenInterfaces.toStdString());
    settings.set_str(lt::settings_pack::user_agent, "Nashi Torrent");
    settings.set_bool(lt::settings_pack::enable_dht, options.discovery);
    settings.set_bool(lt::settings_pack::enable_lsd, options.discovery);
    settings.set_bool(lt::settings_pack::enable_upnp, options.discovery);
    settings.set_bool(lt::settings_pack::enable_natpmp, options.discovery);
    // Les tests relient deux sessions de la même machine
    settings.set_bool(lt::settings_pack::allow_multiple_connections_per_ip, !options.discovery);
    m_session = std::make_unique<lt::session>(lt::session_params(settings));

    QDir().mkpath(m_stateDir);
    restore();

    connect(&m_timer, &QTimer::timeout, this, &TorrentSession::refresh);
    m_timer.start(500);
}

TorrentSession::~TorrentSession()
{
    shutdown();
}

void TorrentSession::restore()
{
    const QDir dir(m_stateDir);
    const QStringList files = dir.entryList({ u"*.resume"_s }, QDir::Files, QDir::Time | QDir::Reversed);
    for (const QString &name : files) {
        QFile file(dir.filePath(name));
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QByteArray data = file.readAll();
        lt::error_code code;
        lt::add_torrent_params params = lt::read_resume_data({ data.constData(), data.size() }, code);
        QString error;
        if (!code)
            insert(std::move(params), file.fileName(), &error);
    }
}

bool TorrentSession::insert(lt::add_torrent_params params, const QString &resumeFile, QString *error)
{
    // Pas de file d'attente automatique : pause et reprise sont celles demandées
    params.flags &= ~lt::torrent_flags::auto_managed;
    params.flags |= lt::torrent_flags::duplicate_is_error;

    lt::error_code code;
    Item item;
    item.handle = m_session->add_torrent(params, code);
    if (code) {
        *error = code == lt::errors::duplicate_torrent ? tr("Ce torrent est déjà dans la liste")
                                                       : tr("Ajout impossible : %1").arg(QString::fromStdString(code.message()));
        return false;
    }
    item.id = m_nextId++;
    item.resumeFile = resumeFile;
    read(item);

    beginInsertRows({}, count(), count());
    m_items.push_back(std::move(item));
    endInsertRows();
    emit countChanged();
    emit statsChanged();
    return true;
}

QString TorrentSession::add(const QString &source)
{
    lt::add_torrent_params params;
    QString error;
    if (!parse(source, params, &error))
        return error;
    params.save_path = QFile::encodeName(m_savePath).toStdString();
    params.flags &= ~lt::torrent_flags::paused;
    QDir().mkpath(m_savePath);

    const QString resumeFile = m_stateDir + u'/' + hashName(params) + u".resume"_s;
    // Écrit tout de suite : un arrêt brutal ne doit pas oublier l'ajout
    lt::add_torrent_params saved = params;
    saved.flags &= ~lt::torrent_flags::auto_managed;
    if (!insert(std::move(params), resumeFile, &error))
        return error;
    writeFile(resumeFile, lt::write_resume_data_buf(saved));
    return {};
}

QString TorrentSession::describe(const QString &source) const
{
    lt::add_torrent_params params;
    QString error;
    if (!parse(source, params, &error))
        return {};
    const std::string name = params.ti ? params.ti->name() : params.name;
    return name.empty() ? hashName(params) : QString::fromStdString(name);
}

int TorrentSession::row(int id) const
{
    const auto it = std::find_if(m_items.begin(), m_items.end(), [id](const Item &item) { return item.id == id; });
    return it == m_items.end() ? -1 : int(it - m_items.begin());
}

int TorrentSession::row(const lt::torrent_handle &handle) const
{
    const auto it = std::find_if(m_items.begin(), m_items.end(),
        [&handle](const Item &item) { return item.handle == handle; });
    return it == m_items.end() ? -1 : int(it - m_items.begin());
}

void TorrentSession::read(Item &item)
{
    const lt::torrent_status status = item.handle.status();
    item.name = QString::fromStdString(status.name);
    if (item.name.isEmpty()) {
        std::ostringstream hex;
        hex << status.info_hashes.get_best();
        item.name = QString::fromStdString(hex.str());
    }
    item.folder = QFile::decodeName(status.save_path.c_str());
    item.paused = bool(status.flags & lt::torrent_flags::paused);
    item.error = status.errc ? QString::fromStdString(status.errc.message()) : QString();
    item.finished = status.is_finished && status.has_metadata;
    item.progress = status.progress;
    item.size = status.total_wanted;
    item.done = status.total_wanted_done;
    item.downRate = status.download_payload_rate;
    item.upRate = status.upload_payload_rate;
    item.peers = status.num_peers;
    item.finishedAt = status.completed_time > 0 ? QDateTime::fromSecsSinceEpoch(status.completed_time) : QDateTime();

    if (status.errc)
        item.state = u"error"_s;
    else if (status.state == lt::torrent_status::checking_files
             || status.state == lt::torrent_status::checking_resume_data)
        item.state = u"checking"_s;
    else if (item.paused)
        item.state = item.finished ? u"done"_s : u"paused"_s;
    else if (status.state == lt::torrent_status::downloading_metadata)
        item.state = u"metadata"_s;
    else
        item.state = item.finished ? u"seeding"_s : u"downloading"_s;
}

void TorrentSession::requestSave(const lt::torrent_handle &handle)
{
    if (handle.is_valid()) {
        handle.save_resume_data(lt::torrent_handle::save_info_dict);
        ++m_pendingSaves;
    }
}

void TorrentSession::handleAlerts()
{
    std::vector<lt::alert *> alerts;
    m_session->pop_alerts(&alerts);
    for (lt::alert *alert : alerts) {
        if (auto *saved = lt::alert_cast<lt::save_resume_data_alert>(alert)) {
            --m_pendingSaves;
            // Retiré entre-temps : son fichier ne doit pas revenir
            const int index = row(saved->handle);
            if (index >= 0)
                writeFile(m_items[index].resumeFile, lt::write_resume_data_buf(saved->params));
        } else if (lt::alert_cast<lt::save_resume_data_failed_alert>(alert)) {
            --m_pendingSaves;
        } else if (auto *done = lt::alert_cast<lt::torrent_finished_alert>(alert)) {
            const int index = row(done->handle);
            if (index < 0)
                continue;
            if (!m_seedAfter)
                done->handle.pause();
            requestSave(done->handle);
            // Aussi levée à la relecture d'un torrent déjà complet : rien à
            // annoncer s'il n'a rien reçu depuis le démarrage
            if (done->handle.status().total_payload_download > 0)
                emit finished(m_items[index].name);
        } else if (auto *metadata = lt::alert_cast<lt::metadata_received_alert>(alert)) {
            requestSave(metadata->handle);
        }
    }
}

void TorrentSession::refresh()
{
    handleAlerts();
    for (Item &item : m_items) {
        read(item);
        // Toutes les 30 s, ce qui a avancé
        if (m_ticks % 60 == 59 && item.handle.need_save_resume_data())
            requestSave(item.handle);
    }
    ++m_ticks;
    if (!m_items.empty())
        emit dataChanged(index(0), index(count() - 1));
    emit statsChanged();
}

void TorrentSession::setPaused(int id, bool paused)
{
    const int index = row(id);
    if (index < 0)
        return;
    const lt::torrent_handle &handle = m_items[index].handle;
    if (paused) {
        handle.pause();
    } else {
        handle.clear_error();
        handle.resume();
    }
    requestSave(handle);
    read(m_items[index]);
    emit dataChanged(this->index(index), this->index(index));
    emit statsChanged();
}

void TorrentSession::pauseAll()
{
    for (const Item &item : m_items)
        setPaused(item.id, true);
}

void TorrentSession::resumeAll()
{
    for (const Item &item : m_items) {
        if (!item.finished || m_seedAfter)
            setPaused(item.id, false);
    }
}

void TorrentSession::remove(int id, bool deleteFiles)
{
    const int index = row(id);
    if (index < 0)
        return;
    m_session->remove_torrent(m_items[index].handle,
        deleteFiles ? lt::session::delete_files : lt::remove_flags_t {});
    QFile::remove(m_items[index].resumeFile);
    beginRemoveRows({}, index, index);
    m_items.erase(m_items.begin() + index);
    endRemoveRows();
    emit countChanged();
    emit statsChanged();
}

void TorrentSession::openFolder(int id) const
{
    const int index = row(id);
    if (index >= 0)
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_items[index].folder));
}

QString TorrentSession::formatSize(double bytes) const
{
    return QLocale().formattedDataSize(qint64(bytes), 1);
}

QString TorrentSession::summary() const
{
    QJsonArray transfers;
    for (const Item &item : m_items) {
        transfers.append(QJsonObject { { u"name"_s, item.name }, { u"state"_s, item.state },
            { u"progress"_s, item.progress }, { u"rate"_s, item.downRate } });
    }
    return QString::fromUtf8(QJsonDocument(transfers).toJson(QJsonDocument::Compact));
}

int TorrentSession::activeCount() const
{
    return int(std::count_if(m_items.begin(), m_items.end(),
        [](const Item &item) { return !item.paused && !item.finished && item.error.isEmpty(); }));
}

double TorrentSession::downloadRate() const
{
    double total = 0;
    for (const Item &item : m_items)
        total += item.downRate;
    return total;
}

double TorrentSession::uploadRate() const
{
    double total = 0;
    for (const Item &item : m_items)
        total += item.upRate;
    return total;
}

void TorrentSession::setSavePath(const QString &path)
{
    if (path.isEmpty() || path == m_savePath)
        return;
    m_savePath = path;
    emit savePathChanged();
}

void TorrentSession::setSeedAfter(bool seed)
{
    if (seed == m_seedAfter)
        return;
    m_seedAfter = seed;
    for (const Item &item : m_items) {
        if (item.finished)
            setPaused(item.id, !seed);
    }
    emit seedAfterChanged();
}

int TorrentSession::listenPort() const
{
    return m_session->listen_port();
}

void TorrentSession::connectPeer(int id, const QString &address, int port)
{
    const int index = row(id);
    if (index >= 0)
        m_items[index].handle.connect_peer(
            { lt::make_address(address.toStdString()), std::uint16_t(port) });
}

void TorrentSession::shutdown()
{
    if (m_closed)
        return;
    m_closed = true;
    m_timer.stop();
    for (const Item &item : m_items)
        requestSave(item.handle);
    QElapsedTimer timer;
    timer.start();
    while (m_pendingSaves > 0 && timer.elapsed() < 5000) {
        m_session->wait_for_alert(lt::milliseconds(100));
        handleAlerts();
    }
}

int TorrentSession::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant TorrentSession::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Item &item = m_items[index.row()];
    switch (role) {
    case IdRole: return item.id;
    case NameRole: return item.name;
    case StateRole: return item.state;
    case PausedRole: return item.paused;
    case FinishedRole: return item.finished;
    case ProgressRole: return item.progress;
    case SizeRole: return double(item.size);
    case DoneRole: return double(item.done);
    case DownRateRole: return item.downRate;
    case UpRateRole: return item.upRate;
    case PeersRole: return item.peers;
    case FolderRole: return item.folder;
    case ErrorRole: return item.error;
    case FinishedAtRole: return item.finishedAt;
    case StageRole: return stage(item);
    }
    return {};
}

QHash<int, QByteArray> TorrentSession::roleNames() const
{
    return {
        { IdRole, "torrentId" }, { NameRole, "name" }, { StateRole, "status" }, { PausedRole, "paused" },
        { FinishedRole, "finished" }, { ProgressRole, "progress" }, { SizeRole, "size" },
        { DoneRole, "done" }, { DownRateRole, "downRate" }, { UpRateRole, "upRate" },
        { PeersRole, "peers" }, { FolderRole, "folder" }, { ErrorRole, "error" },
        { FinishedAtRole, "finishedAt" }, { StageRole, "stage" },
    };
}
