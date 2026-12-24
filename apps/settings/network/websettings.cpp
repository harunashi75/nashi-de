#include "websettings.h"

#include "weblogic.h"

using namespace Qt::StringLiterals;

WebSettings::WebSettings(QObject *parent)
    : QObject(parent)
{
}

QVariantList WebSettings::engines() const
{
    QVariantList list;
    for (const WebLogic::SearchEngine &engine : WebLogic::searchEngines())
        list.append(QVariantMap { { u"id"_s, engine.id }, { u"label"_s, engine.name } });
    return list;
}

QString WebSettings::searchEngine() const
{
    return WebLogic::searchEngine();
}

void WebSettings::setSearchEngine(const QString &id)
{
    WebLogic::setSearchEngine(id);
    emit changed();
}
