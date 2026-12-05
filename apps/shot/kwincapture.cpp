#include "kwincapture.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QPointer>
#include <QThread>

#include <cerrno>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

void KWinCapture::capture(Mode mode, ShotDocument *document, bool pointer)
{
    if (m_busy || !document)
        return;

    int pipe[2];
    if (pipe2(pipe, O_CLOEXEC) != 0) {
        emit failed(QStringLiteral("Impossible de préparer la capture."));
        return;
    }

    QDBusPendingCall call = QDBusPendingCall::fromCompletedCall(QDBusMessage());
    {
        // Le message garde une copie du descripteur : le détruire aussitôt
        const QString method = mode == Window ? QStringLiteral("CaptureInteractive")
            : mode == ActiveWindow ? QStringLiteral("CaptureActiveWindow")
            : mode == CurrentScreen ? QStringLiteral("CaptureActiveScreen")
                                    : QStringLiteral("CaptureWorkspace");
        QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
            QStringLiteral("/org/kde/KWin/ScreenShot2"), QStringLiteral("org.kde.KWin.ScreenShot2"), method);
        QVariantMap options { { QStringLiteral("native-resolution"), true },
            { QStringLiteral("include-cursor"), pointer } };
        QVariantList arguments;
        if (mode == Window)
            arguments << 0u; // une fenêtre, désignée d'un clic
        if (mode == Window || mode == ActiveWindow)
            options.insert(QStringLiteral("include-decoration"), true);
        arguments << options << QVariant::fromValue(QDBusUnixFileDescriptor(pipe[1]));
        message.setArguments(arguments);
        // Le choix de la fenêtre attend l'utilisateur
        call = QDBusConnection::sessionBus().asyncCall(message, 120000);
    }
    close(pipe[1]);
    setBusy(true);

    auto *watcher = new QDBusPendingCallWatcher(call, this);
    const int input = pipe[0];
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
        [this, watcher, input, target = QPointer<ShotDocument>(document)] {
            watcher->deleteLater();
            const QDBusPendingReply<QVariantMap> reply = *watcher;
            if (reply.isError()) {
                close(input);
                setBusy(false);
                const QString name = reply.error().name();
                if (name.endsWith(QLatin1String(".Cancelled")))
                    emit cancelled();
                else if (name.endsWith(QLatin1String(".NoAuthorized")))
                    emit failed(QStringLiteral("KWin refuse la capture : installez Nashi Shot puis rouvrez la session."));
                else
                    emit failed(QStringLiteral("Capture impossible : %1").arg(reply.error().message()));
                return;
            }

            // Lecture hors du fil de l'interface : l'image est volumineuse
            auto *image = new QImage;
            QThread *reader = QThread::create([image, input, description = reply.value()] {
                *image = readImage(input, description);
            });
            connect(reader, &QThread::finished, this, [this, reader, image, target] {
                setBusy(false);
                if (image->isNull() || !target) {
                    emit failed(QStringLiteral("KWin n’a pas transmis l’image."));
                } else {
                    target->setImage(*image);
                    emit captured();
                }
                delete image;
                reader->deleteLater();
            });
            reader->start();
        });
}

QImage KWinCapture::readImage(int fd, const QVariantMap &description)
{
    const int width = description.value(QStringLiteral("width")).toInt();
    const int height = description.value(QStringLiteral("height")).toInt();
    const qsizetype stride = description.value(QStringLiteral("stride")).toLongLong();
    const int format = description.value(QStringLiteral("format")).toInt();

    QByteArray data;
    if (description.value(QStringLiteral("type")).toString() == QLatin1String("raw")
        && width > 0 && height > 0 && width <= 32768 && height <= 32768
        && stride >= width && stride <= 32768 * 16
        && format > QImage::Format_Invalid && format < QImage::NImageFormats) {
        data.resize(stride * height);
        qsizetype done = 0;
        while (done < data.size()) {
            pollfd waiting { fd, POLLIN, 0 };
            const int ready = poll(&waiting, 1, 5000);
            if (ready < 0 && errno == EINTR)
                continue;
            if (ready <= 0)
                break;
            const ssize_t count = read(fd, data.data() + done, data.size() - done);
            if (count < 0 && errno == EINTR)
                continue;
            if (count <= 0)
                break;
            done += count;
        }
        if (done != data.size())
            data.clear();
    }
    close(fd);

    if (data.isEmpty())
        return {};
    const QImage view(reinterpret_cast<const uchar *>(data.constData()), width, height, stride,
        static_cast<QImage::Format>(format));
    // Vue nulle si « stride » est trop court pour le format
    return view.copy();
}

void KWinCapture::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
