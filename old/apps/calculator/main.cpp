#include "calculator.h"
#include "translations.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-calculator"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Calculator"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Calculator"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Calculator.svg")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Nashi::loadTranslations(app, QStringLiteral("nashi-calculator"));

    Calculator calculator(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/history.ini"));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({ { QStringLiteral("calculator"), QVariant::fromValue(&calculator) } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [&app] { app.exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("NashiCalculator", "Main");
    return app.exec();
}
