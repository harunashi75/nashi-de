#include "screenorderlogic.h"

namespace ScreenOrderLogic
{

QString primary(const QList<Output> &outputs)
{
    QString best;
    unsigned bestPriority = 0;
    for (const Output &output : outputs) {
        if (!output.enabled || output.priority == 0)
            continue;
        if (best.isEmpty() || output.priority < bestPriority) {
            best = output.name;
            bestPriority = output.priority;
        }
    }
    return best;
}

QStringList ordered(const QStringList &screens, const QString &primary)
{
    QStringList result = screens;
    const qsizetype index = result.indexOf(primary);
    if (index > 0)
        result.move(index, 0);
    return result;
}

} // namespace ScreenOrderLogic
