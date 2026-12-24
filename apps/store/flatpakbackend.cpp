#include "flatpakbackend.h"

#include <QCoreApplication>
#include <QHash>
#include <QMutex>
#include <QPointer>

// GLib nomme « signals » un champ : à inclure sans les mots-clés de Qt
#undef signals
#include <flatpak.h>
#define signals Q_SIGNALS

using namespace Qt::StringLiterals;

namespace
{
const char *const remoteName = "flathub";

QString message(GError *error)
{
    return error ? QString::fromUtf8(error->message) : QString();
}

template<typename T>
struct GPointer {
    T *p = nullptr;
    GPointer() = default;
    explicit GPointer(T *value) : p(value) {}
    ~GPointer() { if (p) g_object_unref(p); }
    GPointer(const GPointer &) = delete;
    GPointer &operator=(const GPointer &) = delete;
    T *get() const { return p; }
    explicit operator bool() const { return p; }
};

struct RefArray {
    GPtrArray *p = nullptr;
    explicit RefArray(GPtrArray *value) : p(value) {}
    ~RefArray() { if (p) g_ptr_array_unref(p); }
    guint size() const { return p ? p->len : 0; }
    template<typename T> T *at(guint i) const { return static_cast<T *>(g_ptr_array_index(p, i)); }
};

QByteArray bytes(GBytes *data)
{
    if (!data)
        return {};
    gsize size = 0;
    const auto *raw = static_cast<const char *>(g_bytes_get_data(data, &size));
    return QByteArray(raw, qsizetype(size));
}
}

// Vit dans le fil de Flatpak : chaque appel y tourne dans son contexte GLib
class FlatpakWorker : public QObject
{
    Q_OBJECT

public:
    QMutex mutex;
    QHash<int, GCancellable *> cancellables;
    // Arrête les lectures (installés, résumé, mises à jour) à la fermeture
    GCancellable *stop = g_cancellable_new();

    FlatpakInstallation *installation()
    {
        if (!m_installation) {
            GError *error = nullptr;
            m_installation = flatpak_installation_new_system(nullptr, &error);
            if (!m_installation)
                qWarning("Flatpak : %s", error ? error->message : "?");
            g_clear_error(&error);
        }
        return m_installation;
    }

    ~FlatpakWorker() override
    {
        g_object_unref(stop);
        if (m_installation)
            g_object_unref(m_installation);
        if (m_context) {
            g_main_context_pop_thread_default(m_context);
            g_main_context_unref(m_context);
        }
    }

public Q_SLOTS:
    void start()
    {
        // Un contexte à ce fil : les transactions n'empiètent pas sur la
        // boucle de Qt, qui tourne sur le contexte par défaut
        m_context = g_main_context_new();
        g_main_context_push_thread_default(m_context);
    }

    void refresh()
    {
        QHash<QString, FlatpakInstalled> installed;
        QHash<QString, FlatpakAvailable> remote;
        bool ok = false;
        if (FlatpakInstallation *inst = installation()) {
            ok = true;
            GError *error = nullptr;
            RefArray refs(flatpak_installation_list_installed_refs_by_kind(inst, FLATPAK_REF_KIND_APP, stop, &error));
            g_clear_error(&error);
            for (guint i = 0; i < refs.size(); ++i) {
                auto *ref = refs.at<FlatpakInstalledRef>(i);
                FlatpakInstalled item;
                g_autofree char *formatted = flatpak_ref_format_ref(FLATPAK_REF(ref));
                item.ref = QString::fromUtf8(formatted);
                item.version = QString::fromUtf8(flatpak_installed_ref_get_appdata_version(ref));
                item.size = qint64(flatpak_installed_ref_get_installed_size(ref));
                installed.insert(QString::fromUtf8(flatpak_ref_get_name(FLATPAK_REF(ref))), item);
            }
            // Le résumé de Flathub déjà téléchargé ; sinon, le réseau
            RefArray available(flatpak_installation_list_remote_refs_sync_full(inst, remoteName,
                FLATPAK_QUERY_FLAGS_ONLY_CACHED, stop, &error));
            g_clear_error(&error);
            RefArray fresh(available.size() == 0
                ? flatpak_installation_list_remote_refs_sync(inst, remoteName, stop, &error) : nullptr);
            g_clear_error(&error);
            const RefArray &list = available.size() ? available : fresh;
            for (guint i = 0; i < list.size(); ++i) {
                auto *ref = list.at<FlatpakRemoteRef>(i);
                if (flatpak_ref_get_kind(FLATPAK_REF(ref)) != FLATPAK_REF_KIND_APP)
                    continue;
                g_autofree char *formatted = flatpak_ref_format_ref(FLATPAK_REF(ref));
                FlatpakAvailable item;
                item.installedSize = qint64(flatpak_remote_ref_get_installed_size(ref));
                item.downloadSize = qint64(flatpak_remote_ref_get_download_size(ref));
                item.metadata = bytes(flatpak_remote_ref_get_metadata(ref));
                remote.insert(QString::fromUtf8(formatted), item);
            }
        }
        Q_EMIT refreshed(ok, installed, remote);
    }

    void checkUpdates()
    {
        QStringList names;
        if (FlatpakInstallation *inst = installation()) {
            GError *error = nullptr;
            RefArray refs(flatpak_installation_list_installed_refs_for_update(inst, stop, &error));
            if (error)
                qWarning("Flatpak : %s", error->message);
            g_clear_error(&error);
            for (guint i = 0; i < refs.size(); ++i) {
                auto *ref = refs.at<FlatpakInstalledRef>(i);
                if (flatpak_ref_get_kind(FLATPAK_REF(ref)) == FLATPAK_REF_KIND_APP)
                    names.append(QString::fromUtf8(flatpak_ref_get_name(FLATPAK_REF(ref))));
            }
        }
        Q_EMIT updatesChecked(names);
    }

    void updateCatalog()
    {
        gboolean changed = FALSE;
        if (FlatpakInstallation *inst = installation()) {
            GError *error = nullptr;
            if (!flatpak_installation_update_appstream_sync(inst, remoteName, nullptr, &changed, stop, &error))
                qWarning("Flatpak : %s", error ? error->message : "?");
            g_clear_error(&error);
        }
        Q_EMIT catalogUpdated(changed);
    }

    void run(int operation, const QString &verb, const QStringList &refs)
    {
        FlatpakInstallation *inst = installation();
        if (!inst) {
            Q_EMIT finished(operation, false, QCoreApplication::translate("FlatpakBackend", "Flatpak n’est pas utilisable ici."));
            return;
        }
        GCancellable *cancellable = g_cancellable_new();
        {
            QMutexLocker lock(&mutex);
            cancellables.insert(operation, cancellable);
        }
        GError *error = nullptr;
        GPointer<FlatpakTransaction> transaction(flatpak_transaction_new_for_installation(inst, cancellable, &error));
        bool ok = bool(transaction);
        if (ok) {
            // Les environnements (runtimes) viennent de Flathub aussi
            flatpak_transaction_add_default_dependency_sources(transaction.get());
            for (const QString &ref : refs) {
                const QByteArray raw = ref.toUtf8();
                if (verb == "install"_L1)
                    ok = flatpak_transaction_add_install(transaction.get(), remoteName, raw.constData(), nullptr, &error);
                else if (verb == "remove"_L1)
                    ok = flatpak_transaction_add_uninstall(transaction.get(), raw.constData(), &error);
                else
                    ok = flatpak_transaction_add_update(transaction.get(), raw.constData(), nullptr, nullptr, &error);
                if (!ok)
                    break;
            }
        }
        if (ok) {
            m_operation = operation;
            m_done = 0;
            m_count = 0;
            g_signal_connect(transaction.get(), "ready", G_CALLBACK(+[](FlatpakTransaction *t, gpointer self) -> gboolean {
                auto *worker = static_cast<FlatpakWorker *>(self);
                GList *ops = flatpak_transaction_get_operations(t);
                worker->m_count = int(g_list_length(ops));
                g_list_free_full(ops, g_object_unref);
                return TRUE;
            }), this);
            g_signal_connect(transaction.get(), "new-operation", G_CALLBACK(+[](FlatpakTransaction *, FlatpakTransactionOperation *,
                                                                              FlatpakTransactionProgress *progress, gpointer self) {
                flatpak_transaction_progress_set_update_frequency(progress, 300);
                g_signal_connect(progress, "changed", G_CALLBACK(+[](FlatpakTransactionProgress *p, gpointer data) {
                    auto *worker = static_cast<FlatpakWorker *>(data);
                    const int count = qMax(1, worker->m_count);
                    const double part = flatpak_transaction_progress_get_progress(p) / 100.0;
                    Q_EMIT worker->progress(worker->m_operation, qBound(0.0, (worker->m_done + part) / count, 1.0));
                }), self);
            }), this);
            g_signal_connect(transaction.get(), "operation-done", G_CALLBACK(+[](FlatpakTransaction *, FlatpakTransactionOperation *,
                                                                               const char *, int, gpointer self) {
                auto *worker = static_cast<FlatpakWorker *>(self);
                ++worker->m_done;
                Q_EMIT worker->progress(worker->m_operation, qBound(0.0, double(worker->m_done) / qMax(1, worker->m_count), 1.0));
            }), this);
            ok = flatpak_transaction_run(transaction.get(), cancellable, &error);
        }
        // Après un retrait : les environnements que plus rien n'utilise
        if (ok && verb == "remove"_L1)
            removeUnused(inst);

        QString reason;
        if (!ok) {
            if (g_cancellable_is_cancelled(cancellable))
                reason = QCoreApplication::translate("FlatpakBackend", "Arrêté.");
            else if (error && g_error_matches(error, FLATPAK_ERROR, FLATPAK_ERROR_ALREADY_INSTALLED))
                ok = true;
            else
                reason = message(error);
        }
        g_clear_error(&error);
        {
            QMutexLocker lock(&mutex);
            cancellables.remove(operation);
        }
        g_object_unref(cancellable);
        Q_EMIT finished(operation, ok, reason);
    }

Q_SIGNALS:
    void refreshed(bool ok, const QHash<QString, FlatpakInstalled> &installed, const QHash<QString, FlatpakAvailable> &remote);
    void updatesChecked(const QStringList &names);
    void catalogUpdated(bool changed);
    void progress(int operation, double fraction);
    void finished(int operation, bool ok, const QString &error);

private:
    void removeUnused(FlatpakInstallation *inst)
    {
        GError *error = nullptr;
        RefArray unused(flatpak_installation_list_unused_refs(inst, nullptr, nullptr, &error));
        g_clear_error(&error);
        if (unused.size() == 0)
            return;
        GPointer<FlatpakTransaction> transaction(flatpak_transaction_new_for_installation(inst, nullptr, &error));
        g_clear_error(&error);
        if (!transaction)
            return;
        for (guint i = 0; i < unused.size(); ++i) {
            g_autofree char *ref = flatpak_ref_format_ref(FLATPAK_REF(unused.at<FlatpakInstalledRef>(i)));
            flatpak_transaction_add_uninstall(transaction.get(), ref, nullptr);
        }
        flatpak_transaction_run(transaction.get(), nullptr, &error);
        g_clear_error(&error);
    }

    FlatpakInstallation *m_installation = nullptr;
    GMainContext *m_context = nullptr;
    int m_operation = 0;
    int m_done = 0;
    int m_count = 0;
};

FlatpakBackend::FlatpakBackend(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<QHash<QString, FlatpakInstalled>>();
    qRegisterMetaType<QHash<QString, FlatpakAvailable>>();
    m_thread.setObjectName(u"flatpak"_s);
    m_worker = new FlatpakWorker;
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::started, m_worker, &FlatpakWorker::start);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &FlatpakWorker::refreshed, this,
        [this](bool ok, const QHash<QString, FlatpakInstalled> &installed, const QHash<QString, FlatpakAvailable> &remote) {
        m_available = ok;
        m_installed = installed;
        // Un résumé vide (hors ligne) ne fait pas oublier le précédent
        if (!remote.isEmpty())
            m_remote = remote;
        emit refreshed();
    });
    connect(m_worker, &FlatpakWorker::updatesChecked, this, [this](const QStringList &names) {
        m_updates = names;
        emit updatesChecked();
    });
    connect(m_worker, &FlatpakWorker::catalogUpdated, this, &FlatpakBackend::catalogUpdated);
    connect(m_worker, &FlatpakWorker::progress, this, &FlatpakBackend::progress);
    connect(m_worker, &FlatpakWorker::finished, this, &FlatpakBackend::finished);
    m_thread.start();
}

FlatpakBackend::~FlatpakBackend()
{
    {
        QMutexLocker lock(&m_worker->mutex);
        for (GCancellable *cancellable : std::as_const(m_worker->cancellables))
            g_cancellable_cancel(cancellable);
        g_cancellable_cancel(m_worker->stop);
    }
    m_thread.quit();
    m_thread.wait();
}

void FlatpakBackend::refresh()
{
    QMetaObject::invokeMethod(m_worker, &FlatpakWorker::refresh, Qt::QueuedConnection);
}

void FlatpakBackend::checkUpdates()
{
    QMetaObject::invokeMethod(m_worker, &FlatpakWorker::checkUpdates, Qt::QueuedConnection);
}

void FlatpakBackend::updateCatalog()
{
    QMetaObject::invokeMethod(m_worker, &FlatpakWorker::updateCatalog, Qt::QueuedConnection);
}

int FlatpakBackend::run(const QString &verb, const QStringList &refs)
{
    const int operation = ++m_next;
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, operation, verb, refs] {
        worker->run(operation, verb, refs);
    }, Qt::QueuedConnection);
    return operation;
}

void FlatpakBackend::cancel(int operation)
{
    QMutexLocker lock(&m_worker->mutex);
    if (GCancellable *cancellable = m_worker->cancellables.value(operation))
        g_cancellable_cancel(cancellable);
}

#include "flatpakbackend.moc"
