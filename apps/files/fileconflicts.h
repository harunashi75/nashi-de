#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

class KJob;
namespace KIO { class JobUiDelegate; }

// Questions posées par KIO pendant les transferts (nom déjà pris, élément
// illisible…). Files les affiche une à une dans sa propre boîte de dialogue.
class FileConflicts final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Fourni par FileActions")
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)

public:
    using Reply = std::function<void(int result, const QUrl &newUrl)>;

    explicit FileConflicts(QObject *parent = nullptr);

    QVariantMap current() const;
    // Délégué à donner à chaque tâche KIO de Files.
    KIO::JobUiDelegate *createJobDelegate();
    void ask(KJob *job, const QVariantMap &question, Reply reply);

    // choice : cancel, skip, rename, overwrite, resume, retry ou replaceChars.
    Q_INVOKABLE void resolve(const QString &choice, bool applyToAll, const QString &newName = {});

signals:
    void currentChanged();

private:
    struct Request {
        KJob *job;
        QVariantMap question;
        Reply reply;
    };
    void forget(QObject *job);

    QList<Request> m_requests;
};
