#include "xkbregistry.h"

#include "collation.h"
#include <QDir>
#include <QFile>
#include <QXmlStreamReader>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Nashi::Xkb {

namespace {

QVariantMap readXkbChoice(QXmlStreamReader &xml)
{
    QString id;
    QString label;
    while (xml.readNextStartElement()) {
        if (xml.name() == u"name")
            id = xml.readElementText();
        else if (xml.name() == u"description")
            label = xml.readElementText();
        else
            xml.skipCurrentElement();
    }
    return choice(id, label);
}

}

QVariantMap choice(const QString &id, const QString &label)
{
    return {{u"id"_s, id}, {u"label"_s, label.isEmpty() ? id : label}};
}

void sortChoices(QVariantList &choices)
{
    const QCollator collator = Nashi::collator();
    std::stable_sort(choices.begin(), choices.end(), [&collator](const QVariant &a, const QVariant &b)
    {
        return collator.compare(a.toMap().value(u"label"_s).toString(),
                                b.toMap().value(u"label"_s).toString()) < 0;
    });
}

Registry load()
{
    Registry registry;
    auto &layouts = registry.layouts;
    auto &variants = registry.variants;
    const QDir root(qEnvironmentVariable("XKB_CONFIG_ROOT", u"/usr/share/X11/xkb"_s));
    QFile file(root.filePath(u"rules/evdev.xml"_s));
    if (!file.open(QIODevice::ReadOnly))
        return registry;

    QXmlStreamReader xml(&file);
    if (!xml.readNextStartElement())
        return registry;

    while (xml.readNextStartElement()) {
        if (xml.name() != u"layoutList") {
            xml.skipCurrentElement();
            continue;
        }

        while (xml.readNextStartElement()) {
            if (xml.name() != u"layout") {
                xml.skipCurrentElement();
                continue;
            }

            QVariantMap layout;
            QVariantList layoutVariants;
            while (xml.readNextStartElement()) {
                if (xml.name() == u"configItem") {
                    layout = readXkbChoice(xml);
                } else if (xml.name() == u"variantList") {
                    while (xml.readNextStartElement()) {
                        while (xml.readNextStartElement()) {
                            if (xml.name() == u"configItem")
                                layoutVariants.append(readXkbChoice(xml));
                            else
                                xml.skipCurrentElement();
                        }
                    }
                } else {
                    xml.skipCurrentElement();
                }
            }

            const QString id = layout.value(u"id"_s).toString();
            if (!id.isEmpty()) {
                sortChoices(layoutVariants);
                layouts.append(layout);
                variants.insert(id, layoutVariants);
            }
        }
    }
    sortChoices(layouts);
    return registry;
}

}
