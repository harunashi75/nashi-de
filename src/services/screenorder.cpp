#include "screenorder.h"

#include "screenorderlogic.h"

#include <kscreen/config.h>
#include <kscreen/configmonitor.h>
#include <kscreen/getconfigoperation.h>
#include <kscreen/output.h>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QGuiApplication>
#include <QQmlEngine>

ScreenOrder::ScreenOrder(QObject *parent)
    : QObject(parent)
{
}

void ScreenOrder::load()
{
    auto *operation = new KScreen::GetConfigOperation(KScreen::GetConfigOperation::NoEDID);
    if (!operation->exec()) {
        qWarning() << "Nashi: configuration des écrans illisible, premier écran pris comme principal";
        return;
    }
    m_config = operation->config();
    if (!m_config)
        return;

    KScreen::ConfigMonitor::instance()->addConfig(m_config);
    connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged,
        this, &ScreenOrder::update);
    update();
}

void ScreenOrder::update()
{
    QList<ScreenOrderLogic::Output> outputs;
    for (const KScreen::OutputPtr &output : m_config->outputs())
        outputs.append({ output->name(), output->isEnabled(), output->priority() });

    const QString primary = ScreenOrderLogic::primary(outputs);
    if (primary == m_primary)
        return;
    m_primary = primary;
    qInfo().noquote() << "Nashi: écran principal" << (primary.isEmpty() ? QStringLiteral("inconnu") : primary);
    emit primaryChanged();
}

QString ScreenOrder::activeName() const
{
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
        QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QStringLiteral("activeOutputName"));
    // Réponse immédiate de KWin ; un shell figé serait pire qu'un
    // panneau sur l'écran principal
    const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 300);
    return reply.isValid() ? reply.value() : QString();
}

QScreen *ScreenOrder::screen(const QString &name) const
{
    const auto screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        if (screen->name() == name) {
            // Sans parent : le moteur JS le supprimerait au ramassage
            QQmlEngine::setObjectOwnership(screen, QQmlEngine::CppOwnership);
            return screen;
        }
    }
    return nullptr;
}
