#include "nashistyle.h"

#include <QStylePlugin>

class NashiStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "nashistyle.json")

public:
    QStyle *create(const QString &key) override
    {
        return key.compare(QLatin1String("nashi"), Qt::CaseInsensitive) == 0 ? new NashiStyle : nullptr;
    }
};

#include "nashistyleplugin.moc"
