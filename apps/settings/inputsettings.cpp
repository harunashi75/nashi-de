#include "inputsettings.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QCollator>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QXmlStreamReader>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Qt::StringLiterals;

namespace
{
const auto kwinService = u"org.kde.KWin"_s;
const auto pointerPath = u"/org/kde/KWin/InputDevice"_s;
const auto managerInterface = u"org.kde.KWin.InputDeviceManager"_s;
const auto pointerInterface = u"org.kde.KWin.InputDevice"_s;
const auto propertiesInterface = u"org.freedesktop.DBus.Properties"_s;

struct PointerOption
{
    QString property;
    QString capability;
};

const PointerOption pointerOptions[] = {
    {u"pointerAcceleration"_s, u"supportsPointerAcceleration"_s},
    {u"leftHanded"_s, u"supportsLeftHanded"_s},
    {u"naturalScroll"_s, u"supportsNaturalScroll"_s},
    {u"tapToClick"_s, u"tapFingerCount"_s},
    {u"disableWhileTyping"_s, u"supportsDisableWhileTyping"_s},
};

KSharedConfig::Ptr keyboardConfig()
{
    return KSharedConfig::openConfig(u"kxkbrc"_s, KConfig::NoGlobals);
}

QVariantMap choice(const QString &id, const QString &label)
{
    return {{u"id"_s, id}, {u"label"_s, label.isEmpty() ? id : label}};
}

bool hasChoice(const QVariantList &choices, const QString &id)
{
    return std::any_of(choices.cbegin(), choices.cend(), [&id](const QVariant &entry)
    {
        return entry.toMap().value(u"id"_s).toString() == id;
    });
}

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

void sortChoices(QVariantList &choices)
{
    const QCollator collator;
    std::stable_sort(choices.begin(), choices.end(), [&collator](const QVariant &a, const QVariant &b)
    {
        return collator.compare(a.toMap().value(u"label"_s).toString(),
                                b.toMap().value(u"label"_s).toString()) < 0;
    });
}

void loadXkbRegistry(QVariantList &layouts, QHash<QString, QVariantList> &variants)
{
    const QDir root(qEnvironmentVariable("XKB_CONFIG_ROOT", u"/usr/share/X11/xkb"_s));
    QFile file(root.filePath(u"rules/evdev.xml"_s));
    if (!file.open(QIODevice::ReadOnly))
        return;

    QXmlStreamReader xml(&file);
    if (!xml.readNextStartElement())
        return;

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
}

QDBusPendingCall pointerCall(const QString &path, const QString &method, const QVariantList &args)
{
    auto message = QDBusMessage::createMethodCall(kwinService, path, propertiesInterface, method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().asyncCall(message, 2000);
}

QVariantMap pointerState(const QString &id, const QVariantMap &properties)
{
    const bool touchpad = properties.value(u"touchpad"_s).toBool();
    if (!properties.value(u"pointer"_s).toBool() && !touchpad)
        return {};

    auto result = choice(id, properties.value(u"name"_s).toString());
    result.insert(u"touchpad"_s, touchpad);
    for (const auto &option : pointerOptions) {
        if (properties.value(option.capability).toBool() && properties.contains(option.property))
            result.insert(option.property, properties.value(option.property));
    }
    return result.size() > 3 ? result : QVariantMap{};
}

void stripTrailingEmpty(QStringList &values)
{
    while (!values.isEmpty() && values.constLast().isEmpty())
        values.removeLast();
}
}

InputSettings::InputSettings(QObject *parent)
    : QObject(parent)
    , m_keyboardWatcher(KConfigWatcher::create(keyboardConfig()))
{
    loadXkbRegistry(m_layouts, m_variants);
    readKeyboard();
    connect(m_keyboardWatcher.data(), &KConfigWatcher::configChanged, this, &InputSettings::readKeyboard);

    auto bus = QDBusConnection::sessionBus();
    auto *watcher = new QDBusServiceWatcher(kwinService, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &InputSettings::refreshPointers);
    bus.connect(kwinService, pointerPath, managerInterface, u"deviceAdded"_s, this, SLOT(refreshPointers()));
    bus.connect(kwinService, pointerPath, managerInterface, u"deviceRemoved"_s, this, SLOT(refreshPointers()));
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state)
    {
        if (state == Qt::ApplicationActive) {
            readKeyboard();
            refreshPointers();
        }
    });
    refreshPointers();
}

QVariantList InputSettings::layouts() const
{
    auto layouts = m_layouts;
    if (!m_layout.isEmpty() && !hasChoice(layouts, m_layout))
        layouts.prepend(choice(m_layout, m_layout));
    return layouts;
}

QVariantList InputSettings::variants() const
{
    auto variants = m_variants.value(m_layout);
    if (!m_variant.isEmpty() && !hasChoice(variants, m_variant))
        variants.prepend(choice(m_variant, m_variant));
    variants.prepend(choice({}, tr("Par défaut")));
    return variants;
}

void InputSettings::readKeyboard()
{
    auto config = keyboardConfig();
    config->reparseConfiguration();
    const auto group = config->group(u"Layout"_s);
    const auto layouts = group.readEntry("LayoutList", QStringList{});
    const auto variants = group.readEntry("VariantList", QStringList{});
    m_layout = layouts.value(0);
    m_variant = m_layout.isEmpty() ? QString{} : variants.value(0);
    emit keyboardChanged();
}

void InputSettings::setLayout(const QString &layout)
{
    if (layout != m_layout && m_variants.contains(layout))
        saveKeyboard(layout, {});
}

void InputSettings::setVariant(const QString &variant)
{
    if (!m_layout.isEmpty() && variant != m_variant && hasChoice(variants(), variant))
        saveKeyboard(m_layout, variant);
}

void InputSettings::saveKeyboard(const QString &layout, const QString &variant)
{
    auto config = keyboardConfig();
    config->reparseConfiguration();
    auto group = config->group(u"Layout"_s);
    auto layouts = group.readEntry("LayoutList", QStringList{});
    auto variants = group.readEntry("VariantList", QStringList{});
    auto displayNames = group.readEntry("DisplayNames", QStringList{});

    layouts.resize(qMax(qsizetype(1), layouts.size()));
    variants.resize(layouts.size());
    displayNames.resize(layouts.size());
    // Déplace une disposition déjà configurée sans dupliquer son entrée.
    qsizetype existing = -1;
    for (qsizetype i = 0; i < layouts.size(); ++i) {
        if (layouts[i] == layout && variants[i] == variant) {
            existing = i;
            break;
        }
    }
    if (existing >= 0) {
        layouts.swapItemsAt(0, existing);
        variants.swapItemsAt(0, existing);
        displayNames.swapItemsAt(0, existing);
    } else {
        layouts[0] = layout;
        variants[0] = variant;
        displayNames[0].clear();
    }
    stripTrailingEmpty(variants);
    stripTrailingEmpty(displayNames);

    for (const auto key : {"Use", "LayoutList", "VariantList", "DisplayNames"}) {
        if (group.isEntryImmutable(key)) {
            emit failed(tr("La configuration du clavier est verrouillée."));
            return;
        }
    }

    const auto flags = KConfigBase::Normal | KConfigBase::Notify;
    group.writeEntry("Use", true, flags);
    group.writeEntry("LayoutList", layouts, flags);
    group.writeEntry("VariantList", variants, flags);
    group.writeEntry("DisplayNames", displayNames, flags);
    if (!group.sync()) {
        config->markAsClean();
        emit failed(tr("Impossible d’enregistrer la disposition du clavier."));
        return;
    }

    // KWin jusqu’à Plasma 6.4 écoute ce signal. Les versions suivantes
    // rechargent via la notification KConfig émise par sync().
    QDBusConnection::sessionBus().send(QDBusMessage::createSignal(
        u"/Layouts"_s, u"org.kde.keyboard"_s, u"reloadConfig"_s));
    readKeyboard();
}

void InputSettings::refreshPointers()
{
    const quint64 generation = ++m_pointerRefresh;
    auto *watcher = new QDBusPendingCallWatcher(pointerCall(pointerPath, u"Get"_s,
        {managerInterface, u"devicesSysNames"_s}), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *call)
    {
        const QDBusPendingReply<QDBusVariant> reply = *call;
        call->deleteLater();
        if (generation != m_pointerRefresh)
            return;

        const auto names = reply.isValid() ? qdbus_cast<QStringList>(reply.value().variant()) : QStringList{};
        if (names.isEmpty()) {
            updatePointers({}, reply.isValid());
            return;
        }

        struct Snapshot
        {
            QVariantList devices;
            qsizetype remaining;
        bool available = false;
        };
        auto snapshot = std::make_shared<Snapshot>(Snapshot{{}, names.size()});
        for (const auto &id : names) {
            auto *deviceCall = new QDBusPendingCallWatcher(pointerCall(pointerPath + u'/' + id,
                u"GetAll"_s, {pointerInterface}), this);
            connect(deviceCall, &QDBusPendingCallWatcher::finished, this,
                [this, snapshot, generation, id](QDBusPendingCallWatcher *call)
            {
                const QDBusPendingReply<QVariantMap> reply = *call;
                call->deleteLater();
                if (generation != m_pointerRefresh)
                    return;

                if (reply.isValid()) {
                    snapshot->available = true;
                    auto device = pointerState(id, reply.value());
                    if (!device.isEmpty())
                        snapshot->devices.append(device);
                }
                if (--snapshot->remaining == 0)
                    updatePointers(std::move(snapshot->devices), snapshot->available);
            });
        }
    });
}

void InputSettings::updatePointers(QVariantList devices, bool available)
{
    sortChoices(devices);
    m_pointers = std::move(devices);
    m_pointersAvailable = available;
    m_pointersReady = true;
    emit pointersChanged();
}

void InputSettings::setPointerProperty(const QString &id, const QString &property, const QVariant &value)
{
    if (m_busy)
        return;

    const auto device = std::find_if(m_pointers.cbegin(), m_pointers.cend(), [&id](const QVariant &entry)
    {
        return entry.toMap().value(u"id"_s).toString() == id;
    });
    const auto option = std::find_if(std::begin(pointerOptions), std::end(pointerOptions),
        [&property](const PointerOption &item) { return item.property == property; });
    if (option == std::end(pointerOptions) || device == m_pointers.cend() || !device->toMap().contains(property))
        return;

    QVariant setting = value.toBool();
    if (property == u"pointerAcceleration") {
        const double speed = value.toDouble();
        if (!std::isfinite(speed))
            return;
        setting = qBound(-1.0, speed, 1.0);
    }

    m_busy = true;
    emit busyChanged();
    const auto path = pointerPath + u'/' + id;
    auto *watcher = new QDBusPendingCallWatcher(pointerCall(path, u"Set"_s,
        {pointerInterface, property, QVariant::fromValue(QDBusVariant(setting))}), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
        [this, path, property, setting](QDBusPendingCallWatcher *call)
    {
        const QDBusPendingReply<> reply = *call;
        call->deleteLater();
        if (reply.isError()) {
            m_busy = false;
            emit busyChanged();
            emit failed(tr("KWin n’a pas pu appliquer le réglage du pointeur."));
            refreshPointers();
            return;
        }

        auto *check = new QDBusPendingCallWatcher(pointerCall(path, u"Get"_s, {pointerInterface, property}), this);
        connect(check, &QDBusPendingCallWatcher::finished, this,
            [this, setting](QDBusPendingCallWatcher *call)
        {
            const QDBusPendingReply<QDBusVariant> reply = *call;
            call->deleteLater();
            if (reply.isError() || reply.value().variant() != setting)
                emit failed(tr("KWin n’a pas confirmé le réglage du pointeur."));
            m_busy = false;
            emit busyChanged();
            refreshPointers();
        });
    });
}
