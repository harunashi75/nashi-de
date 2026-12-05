#include "decorationtheme.h"

#include "thememanager.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDebug>
#include <QFile>
#include <QSaveFile>

void followDecorationTheme(QObject *parent)
{
    const QString sources = qEnvironmentVariable("NASHI_DECORATIONS");
    const QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (sources.isEmpty() || runtime.isEmpty())
        return;

    auto *theme = new ThemeManager(parent);
    const auto apply = [theme, sources, runtime] {
        QFile source(sources + (theme->dark() ? QStringLiteral("/dark/kwinrc") : QStringLiteral("/light/kwinrc")));
        QSaveFile target(runtime + QStringLiteral("/nashi-config/kwinrc"));
        if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly)
            || target.write(source.readAll()) < 0 || !target.commit()) {
            qWarning() << "Nashi: décoration des fenêtres non mise à jour";
            return;
        }
        QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
            QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QStringLiteral("reconfigure")));
    };
    QObject::connect(theme, &ThemeManager::darkChanged, theme, apply);
    apply();
}
