#include "terminalsettings.h"

#include <QSettings>

TerminalSettings TerminalSettings::load()
{
    const QSettings stored;
    const TerminalSettings defaults;
    TerminalSettings settings;
    settings.shell = stored.value(QStringLiteral("shell")).toString();
    settings.fontSize = qBound(MinimumFontSize,
        stored.value(QStringLiteral("fontSize"), defaults.fontSize).toInt(), MaximumFontSize);
    settings.historyLimit = qBound(0,
        stored.value(QStringLiteral("scrollbackLines"), defaults.historyLimit).toInt(), MaximumHistory);
    settings.notifications = stored.value(QStringLiteral("bellNotifications"), defaults.notifications).toBool();
    settings.fontFamily = stored.value(QStringLiteral("fontFamily")).toString();
    settings.lineSpacing = qBound(0,
        stored.value(QStringLiteral("lineSpacing"), defaults.lineSpacing).toInt(), MaximumLineSpacing);
    settings.cursorStyle = qBound(0, stored.value(QStringLiteral("cursorStyle"), defaults.cursorStyle).toInt(), 3);
    settings.cursorBlink = stored.value(QStringLiteral("cursorBlink"), defaults.cursorBlink).toBool();
    settings.copyOnSelect = stored.value(QStringLiteral("copyOnSelect"), defaults.copyOnSelect).toBool();
    settings.middlePaste = stored.value(QStringLiteral("middleClickPaste"), defaults.middlePaste).toBool();
    return settings;
}

void TerminalSettings::save() const
{
    QSettings stored;
    stored.setValue(QStringLiteral("fontFamily"), fontFamily);
    stored.setValue(QStringLiteral("lineSpacing"), lineSpacing);
    stored.setValue(QStringLiteral("cursorStyle"), cursorStyle);
    stored.setValue(QStringLiteral("cursorBlink"), cursorBlink);
    stored.setValue(QStringLiteral("copyOnSelect"), copyOnSelect);
    stored.setValue(QStringLiteral("middleClickPaste"), middlePaste);
    stored.setValue(QStringLiteral("shell"), shell);
    stored.setValue(QStringLiteral("fontSize"), fontSize);
    stored.setValue(QStringLiteral("scrollbackLines"), historyLimit);
    stored.setValue(QStringLiteral("bellNotifications"), notifications);
}
