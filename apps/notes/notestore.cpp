#include "notestore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

NoteStore::NoteStore(const QString &path, QObject *parent)
    : QObject(parent)
    , m_path(path)
{
    load();
}

// Un fichier illisible n'est jamais écrasé : load() échoue et les
// écritures sont refusées tant qu'il n'est pas réparé.
bool NoteStore::load()
{
    m_error.clear();
    QFile file(m_path);
    if (!file.exists()) {
        m_notes = {};
        return true;
    }
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (document.isArray()) {
            m_notes = document.array();
            return true;
        }
    }
    m_notes = {};
    m_error = QStringLiteral("Impossible de lire les notes (%1).").arg(m_path);
    return false;
}

void NoteStore::notify()
{
    ++m_revision;
    emit changed();
}

void NoteStore::reload()
{
    load();
    notify();
}

QVariantList NoteStore::notes(const QString &query) const
{
    const QString wanted = query.trimmed();
    QVariantList result;
    for (const QJsonValue &value : m_notes) {
        const QJsonObject note = value.toObject();
        const QString content = note.value(QLatin1String("title")).toString() + QLatin1Char(' ')
            + note.value(QLatin1String("text")).toString();
        if (content.contains(wanted, Qt::CaseInsensitive))
            result.append(note.toVariantMap());
    }
    std::stable_sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("updated")).toLongLong()
            > b.toMap().value(QStringLiteral("updated")).toLongLong();
    });
    return result;
}

QVariantMap NoteStore::note(const QString &id) const
{
    for (const QJsonValue &value : m_notes) {
        if (value.toObject().value(QLatin1String("id")).toString() == id)
            return value.toObject().toVariantMap();
    }
    return {};
}

// Remplacement vide : suppression. Seule la note visée change, pour ne
// pas perdre ce qu'une autre fenêtre a écrit entre-temps.
bool NoteStore::update(const QString &id, const QJsonObject &replacement)
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QLockFile lock(m_path + QStringLiteral(".lock"));
    if (!lock.tryLock(2000)) {
        m_error = QStringLiteral("Impossible d’enregistrer : fichier occupé.");
        return false;
    }
    if (!load())
        return false;

    QJsonArray notes = m_notes;
    qsizetype index = 0;
    while (index < notes.size() && notes.at(index).toObject().value(QLatin1String("id")).toString() != id)
        ++index;
    if (replacement.isEmpty()) {
        if (index < notes.size())
            notes.removeAt(index);
    } else if (index < notes.size()) {
        notes.replace(index, replacement);
    } else {
        notes.append(replacement);
    }

    QSaveFile file(m_path);
    const QByteArray data = QJsonDocument(notes).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        m_error = QStringLiteral("Impossible d’enregistrer : %1").arg(file.errorString());
        return false;
    }
    m_notes = notes;
    return true;
}

QString NoteStore::save(const QString &id, const QString &title, const QString &text)
{
    const QString key = id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id;
    const bool ok = update(key, {
        { QStringLiteral("id"), key },
        { QStringLiteral("title"), title },
        { QStringLiteral("text"), text },
        { QStringLiteral("updated"), QDateTime::currentMSecsSinceEpoch() },
    });
    notify();
    return ok ? key : QString();
}

bool NoteStore::remove(const QString &id)
{
    const bool ok = update(id, {});
    notify();
    return ok;
}

QString NoteStore::exportPath(const QString &title) const
{
    static const QRegularExpression forbidden(QStringLiteral("[\\\\/:*?\"<>|\\x00-\\x1f]"));
    QString name = title.trimmed().left(60);
    name.replace(forbidden, QStringLiteral("_"));
    if (name.isEmpty() || name.startsWith(QLatin1Char('.')))
        name.prepend(QStringLiteral("note"));

    const QDir folder(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    QString path = folder.filePath(name + QStringLiteral(".txt"));
    for (int n = 2; QFileInfo::exists(path); ++n)
        path = folder.filePath(QStringLiteral("%1 (%2).txt").arg(name).arg(n));
    return path;
}

QString NoteStore::exportText(const QString &path, const QString &title, const QString &text) const
{
    QString target = path.trimmed();
    if (target.startsWith(QLatin1String("~/")))
        target.replace(0, 1, QDir::homePath());
    const QFileInfo info(target);
    if (target.isEmpty() || !info.isAbsolute())
        return QStringLiteral("Indiquez un chemin complet.");
    if (info.exists())
        return QStringLiteral("Ce fichier existe déjà.");
    if (!QDir().mkpath(info.absolutePath()))
        return QStringLiteral("Impossible de créer le dossier.");

    QFile file(target);
    const QByteArray data = (title + QStringLiteral("\n\n") + text).toUtf8();
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || file.write(data) != data.size() || !file.flush())
        return QStringLiteral("Impossible d’exporter : %1").arg(file.errorString());
    return {};
}
