#include "appcontrols.h"

#include <QCoreApplication>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QJsonDocument>

namespace {

class ControlsAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Controls")
    Q_PROPERTY(QString Name READ name)
    Q_PROPERTY(QString Title READ title)
    Q_PROPERTY(bool Active READ active)
    Q_PROPERTY(QString Parts READ parts)

public:
    explicit ControlsAdaptor(AppControls *controls) : QDBusAbstractAdaptor(controls), m_controls(controls) {}

    QString name() const { return m_controls->name(); }
    QString title() const { return m_controls->title(); }
    bool active() const { return m_controls->active(); }
    QString parts() const { return QString::fromUtf8(m_controls->json()); }

public slots:
    void Activate(const QString &kind, const QString &value) { emit m_controls->activated(kind, value); }

private:
    AppControls *m_controls;
};

// Une app peut avoir plusieurs fenêtres : chaque déclaration a son nom et son chemin
int s_instances = 0;

}

AppControls::AppControls(QObject *parent) : QObject(parent)
{
    const QString instance = QStringLiteral("p%1x%2").arg(QCoreApplication::applicationPid()).arg(++s_instances);
    m_service = QLatin1String(ServicePrefix) + instance;
    m_path = QLatin1String(PathPrefix) + instance;
    new ControlsAdaptor(this);
    auto bus = QDBusConnection::sessionBus();
    bus.registerObject(m_path, this, QDBusConnection::ExportAdaptors);
    bus.registerService(m_service);
}

AppControls::~AppControls()
{
    auto bus = QDBusConnection::sessionBus();
    bus.unregisterObject(m_path);
    bus.unregisterService(m_service);
}

QByteArray AppControls::json() const
{
    return QJsonDocument::fromVariant(m_parts).toJson(QJsonDocument::Compact);
}

#include "appcontrols.moc"
