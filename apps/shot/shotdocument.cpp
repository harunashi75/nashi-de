#include "shotdocument.h"

#include <KSystemClipboard>

#include <QClipboard>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QStandardPaths>

void ShotDocument::setImage(const QImage &image)
{
    m_images.clear();
    if (!image.isNull())
        m_images << image;
    emit imageChanged();
    setSaved(false);
}

bool ShotDocument::crop(int x, int y, int width, int height)
{
    const QRect area = QRect(x, y, width, height).intersected(image().rect());
    if (area.width() < 2 || area.height() < 2 || area == image().rect())
        return false;
    m_images << image().copy(area);
    emit imageChanged();
    setSaved(false);
    return true;
}

void ShotDocument::undo()
{
    if (!canUndo())
        return;
    m_images.removeLast();
    emit imageChanged();
    setSaved(false);
}

void ShotDocument::copy() const
{
    if (!empty())
        QGuiApplication::clipboard()->setImage(image());
}

void ShotDocument::copyAndHold()
{
    if (empty())
        return;
    // KSystemClipboard fonctionne aussi sans fenêtre active sous Wayland
    auto *data = new QMimeData;
    data->setImageData(image());
    auto *clipboard = KSystemClipboard::instance();
    clipboard->setMimeData(data, QClipboard::Clipboard);
    connect(clipboard, &KSystemClipboard::changed, this,
        [this, clipboard, data](QClipboard::Mode mode) {
            if (mode == QClipboard::Clipboard && clipboard->mimeData(mode) != data)
                emit clipboardReleased();
        });
}

bool ShotDocument::saveAs(const QString &path)
{
    if (empty() || path.isEmpty())
        return false;
    const QFileInfo file(path);
    if (!QDir().mkpath(file.absolutePath()))
        return false;
    if (!image().save(file.absoluteFilePath(), file.suffix().isEmpty() ? "PNG" : nullptr))
        return false;
    setSaved(true);
    return true;
}

void ShotDocument::notify(const QString &title, const QString &body) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    message.setArguments({ QStringLiteral("Nashi Shot"), 0u, QStringLiteral("org.nashi.Shot"),
        title, body, QStringList(), QVariantMap(), 5000 });
    // Bloquant (court) : le programme peut quitter juste après
    QDBusConnection::sessionBus().call(message, QDBus::Block, 2000);
}

static QString screenshotFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
        + QStringLiteral("/Screenshots");
}

static QString screenshotName()
{
    return QStringLiteral("Nashi-Shot_")
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
}

QString ShotDocument::save()
{
    return saveTo(screenshotFolder(), screenshotName());
}

QString ShotDocument::suggestedPath() const
{
    return screenshotFolder() + QLatin1Char('/') + screenshotName() + QStringLiteral(".png");
}

QString ShotDocument::saveTo(const QString &folder, const QString &baseName)
{
    if (empty() || !QDir().mkpath(folder))
        return {};

    QString path = folder + QLatin1Char('/') + baseName + QStringLiteral(".png");
    for (int number = 2; QFile::exists(path); ++number)
        path = QStringLiteral("%1/%2_%3.png").arg(folder, baseName).arg(number);

    if (!image().save(path, "PNG"))
        return {};
    setSaved(true);
    return path;
}

void ShotDocument::setSaved(bool saved)
{
    if (m_saved == saved)
        return;
    m_saved = saved;
    emit savedChanged();
}
