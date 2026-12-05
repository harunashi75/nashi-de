#pragma once

#include <QImage>
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "shotdocument.h"

// Capture par KWin (org.kde.KWin.ScreenShot2). KWin ne l'accorde
// qu'à l'exécutable installé que désigne org.nashi.Shot.desktop.
class KWinCapture : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    enum Mode { Workspace, Window, ActiveWindow, CurrentScreen };
    Q_ENUM(Mode)

    using QObject::QObject;

    bool busy() const { return m_busy; }

    // Remplace l'image du document en cas de réussite
    Q_INVOKABLE void capture(KWinCapture::Mode mode, ShotDocument *document, bool pointer = false);

    // Lit l'image brute que KWin écrit dans le tube ; ferme « fd »
    static QImage readImage(int fd, const QVariantMap &description);

signals:
    void busyChanged();
    void captured();
    void cancelled();
    void failed(const QString &message);

private:
    void setBusy(bool busy);

    bool m_busy = false;
};
