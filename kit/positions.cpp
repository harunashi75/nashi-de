#include "positions.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr qint64 Beginning = 10 * 1000;
constexpr qint64 Ending = 30 * 1000;

}

Positions::Positions(QObject *parent)
    : Positions(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + u"/positions.json"_s, parent)
{
}

Positions::Positions(const QString &path, QObject *parent) : QObject(parent), m_path(path)
{
}

QJsonObject Positions::read() const
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

int Positions::page(const QUrl &file) const
{
    return read().value(file.toLocalFile()).toObject().value("page"_L1).toInt();
}

qint64 Positions::time(const QUrl &file) const
{
    return read().value(file.toLocalFile()).toObject().value("time"_L1).toInteger();
}

void Positions::setPage(const QUrl &file, int page)
{
    if (!file.isLocalFile())
        return;
    store(file.toLocalFile(), page > 0 ? QJsonObject { { u"page"_s, page } } : QJsonObject());
}

void Positions::setTime(const QUrl &file, qint64 position, qint64 duration)
{
    // Durée encore inconnue : rien à en dire
    if (duration <= 0 || !file.isLocalFile())
        return;
    const bool worth = duration >= MinimumDuration && position >= Beginning
        && position < duration - std::max(Ending, duration / 20);
    store(file.toLocalFile(), worth ? QJsonObject { { u"time"_s, position } } : QJsonObject());
}

QVariantMap Positions::caret(const QString &path) const
{
    QJsonObject values = read().value(path).toObject();
    values.remove("at"_L1);
    return values.toVariantMap();
}

void Positions::setCaret(const QString &path, int start, int end, int cursor, int scroll)
{
    if (path.isEmpty())
        return;
    QJsonObject values;
    if (end > 0 || cursor > 0 || scroll > 0)
        values = { { u"start"_s, start }, { u"end"_s, end }, { u"cursor"_s, cursor }, { u"scroll"_s, scroll } };
    store(path, values);
}

void Positions::store(const QString &name, QJsonObject values)
{
    QJsonObject all = read();
    if (values.isEmpty()) {
        if (!all.contains(name))
            return;
        all.remove(name);
    } else {
        QJsonObject known = all.value(name).toObject();
        known.remove("at"_L1);
        if (known == values)
            return;
        values.insert(u"at"_s, QDateTime::currentMSecsSinceEpoch());
        all.insert(name, values);
        while (all.size() > MaxFiles) {
            const auto oldest = std::min_element(all.begin(), all.end(), [](const QJsonValue &a, const QJsonValue &b) {
                return a.toObject().value("at"_L1).toInteger() < b.toObject().value("at"_L1).toInteger();
            });
            all.erase(oldest);
        }
    }
    if (!QDir().mkpath(QFileInfo(m_path).path()))
        return;
    QSaveFile out(m_path);
    if (!out.open(QIODevice::WriteOnly))
        return;
    out.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    out.write(QJsonDocument(all).toJson(QJsonDocument::Compact));
    out.commit();
}
