#include "welcomestate.h"

namespace WelcomeState
{

namespace
{
const QString DoneKey = QStringLiteral("welcome/done");
}

bool shouldShow(QSettings &settings)
{
    settings.sync();
    if (settings.value(DoneKey, false).toBool())
        return false;
    if (!settings.allKeys().isEmpty()) {
        markDone(settings);
        return false;
    }
    return true;
}

void markDone(QSettings &settings)
{
    settings.setValue(DoneKey, true);
    settings.sync();
}

} // namespace WelcomeState
