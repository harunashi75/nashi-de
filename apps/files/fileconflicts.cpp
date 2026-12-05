#include "fileconflicts.h"

#include <KFileUtils>
#include <KIO/AskUserActionInterface>
#include <KIO/JobUiDelegate>
#include <KIO/WidgetsAskUserActionHandler>
#include <KJob>

#include <QDateTime>
#include <QLocale>

namespace {
// KIO passe -1 quand la taille est inconnue.
QString formatSize(KIO::filesize_t size)
{
    return size == KIO::filesize_t(-1) ? QString() : QLocale().formattedDataSize(qint64(size));
}

QString formatDate(const QDateTime &date)
{
    return date.isValid() ? QLocale().toString(date, QLocale::ShortFormat) : QString();
}

QUrl folderOf(const QUrl &url)
{
    return url.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
}

// Délégué d’une tâche : les conflits et les erreurs vont à la boîte de Files,
// le reste (certificats, messages des workers) garde les fenêtres de KIO.
class AskUserHandler final : public KIO::AskUserActionInterface
{
    Q_OBJECT

public:
    explicit AskUserHandler(FileConflicts *conflicts)
        : m_conflicts(conflicts)
        , m_fallback(new KIO::WidgetsAskUserActionHandler(this))
    {
        connect(m_fallback, &AskUserActionInterface::askUserDeleteResult, this, &AskUserActionInterface::askUserDeleteResult);
        connect(m_fallback, &AskUserActionInterface::messageBoxResult, this, &AskUserActionInterface::messageBoxResult);
        connect(m_fallback, &AskUserActionInterface::askIgnoreSslErrorsResult, this, &AskUserActionInterface::askIgnoreSslErrorsResult);
    }

    void askUserRename(KJob *job, const QString &, const QUrl &src, const QUrl &dest,
                       KIO::RenameDialog_Options options, KIO::filesize_t sizeSrc, KIO::filesize_t sizeDest,
                       const QDateTime &, const QDateTime &, const QDateTime &mtimeSrc,
                       const QDateTime &mtimeDest) override
    {
        const bool itself = options & KIO::RenameDialog_OverwriteItself;
        const QUrl folder = folderOf(dest);
        const QVariantMap question {
            { QStringLiteral("kind"), QStringLiteral("rename") },
            { QStringLiteral("name"), dest.fileName() },
            { QStringLiteral("folder"), folder.fileName().isEmpty() ? folder.toDisplayString(QUrl::PreferLocalFile)
                                                                  : folder.fileName() },
            { QStringLiteral("destUrl"), dest },
            { QStringLiteral("itself"), itself },
            { QStringLiteral("sourceIsDir"), bool(options & KIO::RenameDialog_SourceIsDirectory) },
            { QStringLiteral("destIsDir"), bool(options & KIO::RenameDialog_DestIsDirectory) },
            { QStringLiteral("canOverwrite"), bool(options & KIO::RenameDialog_Overwrite) && !itself },
            { QStringLiteral("canSkip"), bool(options & KIO::RenameDialog_Skip) },
            { QStringLiteral("canRename"), !(options & KIO::RenameDialog_NoRename) },
            { QStringLiteral("canResume"), bool(options & KIO::RenameDialog_Resume) },
            { QStringLiteral("multiple"), bool(options & KIO::RenameDialog_MultipleItems) },
            { QStringLiteral("suggestedName"), KFileUtils::suggestName(folder, dest.fileName()) },
            { QStringLiteral("source"), src.toDisplayString(QUrl::PreferLocalFile) },
            { QStringLiteral("sourceSize"), formatSize(sizeSrc) },
            { QStringLiteral("destSize"), formatSize(sizeDest) },
            { QStringLiteral("sourceDate"), formatDate(mtimeSrc) },
            { QStringLiteral("destDate"), formatDate(mtimeDest) },
            { QStringLiteral("sourceNewer"), mtimeSrc.isValid() && mtimeDest.isValid() && mtimeSrc > mtimeDest },
            { QStringLiteral("destNewer"), mtimeSrc.isValid() && mtimeDest.isValid() && mtimeDest > mtimeSrc },
        };
        ask(job, question, [this, job](int result, const QUrl &newUrl) {
            emit askUserRenameResult(KIO::RenameDialog_Result(result), newUrl, job);
        });
    }

    void askUserSkip(KJob *job, KIO::SkipDialog_Options options, const QString &errorText) override
    {
        const QVariantMap question {
            { QStringLiteral("kind"), QStringLiteral("skip") },
            { QStringLiteral("message"), errorText },
            { QStringLiteral("canSkip"), true },
            { QStringLiteral("canRetry"), !(options & KIO::SkipDialog_Hide_Retry) },
            { QStringLiteral("canReplaceChars"), bool(options & KIO::SkipDialog_Replace_Invalid_Chars) },
            { QStringLiteral("multiple"), bool(options & KIO::SkipDialog_MultipleItems) },
        };
        ask(job, question, [this, job](int result, const QUrl &) {
            emit askUserSkipResult(KIO::SkipDialog_Result(result), job);
        });
    }

    void askUserDelete(const QList<QUrl> &urls, DeletionType deletionType, ConfirmationType confirmationType,
                       QWidget *parent) override
    {
        m_fallback->askUserDelete(urls, deletionType, confirmationType, parent);
    }

    void requestUserMessageBox(MessageDialogType type, const QString &text, const QString &title,
                               const QString &primaryActionText, const QString &secondaryActionText,
                               const QString &primaryActionIconName, const QString &secondaryActionIconName,
                               const QString &dontAskAgainName, const QString &details, QWidget *parent) override
    {
        m_fallback->requestUserMessageBox(type, text, title, primaryActionText, secondaryActionText,
                                          primaryActionIconName, secondaryActionIconName, dontAskAgainName,
                                          details, parent);
    }

    void askIgnoreSslErrors(const QVariantMap &sslErrorData, QWidget *parent) override
    {
        m_fallback->askIgnoreSslErrors(sslErrorData, parent);
    }

private:
    void ask(KJob *job, const QVariantMap &question, FileConflicts::Reply reply)
    {
        if (!m_conflicts) {
            reply(KIO::Result_Cancel, {});
            return;
        }
        // Le délégué meurt avec sa tâche : une réponse tardive est ignorée.
        m_conflicts->ask(job, question, [guard = QPointer<AskUserHandler>(this), reply = std::move(reply)](int result, const QUrl &url) {
            if (guard)
                reply(result, url);
        });
    }

    QPointer<FileConflicts> m_conflicts;
    KIO::WidgetsAskUserActionHandler *m_fallback;
};
// KIO ne laisse passer ses propres interfaces qu’à une classe dérivée.
class FilesJobDelegate final : public KIO::JobUiDelegate
{
public:
    explicit FilesJobDelegate(AskUserHandler *handler)
        : KIO::JobUiDelegate(KJobUiDelegate::AutoHandlingDisabled, nullptr, {handler})
    {
    }
};
}

FileConflicts::FileConflicts(QObject *parent)
    : QObject(parent)
{
}

QVariantMap FileConflicts::current() const
{
    return m_requests.isEmpty() ? QVariantMap() : m_requests.constFirst().question;
}

KIO::JobUiDelegate *FileConflicts::createJobDelegate()
{
    auto *handler = new AskUserHandler(this);
    auto *delegate = new FilesJobDelegate(handler);
    if (!handler->parent())
        handler->setParent(delegate);
    return delegate;
}

void FileConflicts::ask(KJob *job, const QVariantMap &question, Reply reply)
{
    if (!job) {
        reply(0, {});
        return;
    }
    connect(job, &QObject::destroyed, this, &FileConflicts::forget, Qt::UniqueConnection);
    m_requests.append({job, question, std::move(reply)});
    if (m_requests.size() == 1)
        emit currentChanged();
}

void FileConflicts::forget(QObject *job)
{
    if (m_requests.isEmpty())
        return;
    const bool front = m_requests.constFirst().job == job;
    m_requests.removeIf([job](const Request &request) { return request.job == job; });
    if (front)
        emit currentChanged();
}

void FileConflicts::resolve(const QString &choice, bool applyToAll, const QString &newName)
{
    if (m_requests.isEmpty())
        return;
    const auto request = m_requests.takeFirst();

    const auto &question = request.question;
    const auto allowed = [&question](const char *key) { return question.value(QLatin1String(key)).toBool(); };
    int result = KIO::Result_Cancel;
    QUrl url;
    if (choice == QLatin1String("skip") && allowed("canSkip")) {
        result = applyToAll ? KIO::Result_AutoSkip : KIO::Result_Skip;
    } else if (choice == QLatin1String("overwrite") && allowed("canOverwrite")) {
        result = applyToAll ? KIO::Result_OverwriteAll : KIO::Result_Overwrite;
    } else if (choice == QLatin1String("resume") && allowed("canResume")) {
        result = applyToAll ? KIO::Result_ResumeAll : KIO::Result_Resume;
    } else if (choice == QLatin1String("retry") && allowed("canRetry")) {
        result = KIO::Result_Retry;
    } else if (choice == QLatin1String("replaceChars") && allowed("canReplaceChars")) {
        result = applyToAll ? KIO::Result_ReplaceAllInvalidChars : KIO::Result_ReplaceInvalidChars;
    } else if (choice == QLatin1String("rename") && allowed("canRename")) {
        // « Renommer tout » : KIO choisit les noms suivants lui-même.
        const QString name = applyToAll || newName.trimmed().isEmpty()
            ? question.value(QStringLiteral("suggestedName")).toString() : newName;
        if (name.contains(QLatin1Char('/')) || name == QLatin1String(".") || name == QLatin1String("..")) {
            m_requests.prepend(request);
            return;
        }
        url = question.value(QStringLiteral("destUrl")).toUrl().adjusted(QUrl::RemoveFilename);
        url.setPath(url.path() + name);
        result = applyToAll ? KIO::Result_AutoRename : KIO::Result_Rename;
    }
    emit currentChanged();
    request.reply(result, url);
}

#include "fileconflicts.moc"
