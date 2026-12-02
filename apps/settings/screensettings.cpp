#include "screensettings.h"

#include <kscreen/config.h>
#include <kscreen/configmonitor.h>
#include <kscreen/getconfigoperation.h>
#include <kscreen/mode.h>
#include <kscreen/output.h>
#include <kscreen/setconfigoperation.h>

#include <QLoggingCategory>
#include <QLocale>
#include <QRect>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>

using namespace Qt::StringLiterals;

namespace
{
using namespace KScreen;
constexpr auto requireEnabled = Config::ValidityFlag::RequireAtLeastOneEnabledScreen;
constexpr int ConfirmSeconds = 15;
constexpr int PositionLimit = 32000;
Q_LOGGING_CATEGORY(screenLog, "nashi.settings.screens")

QSize logicalSize(const OutputPtr &output)
{
    const auto mode = output->currentMode();
    if (!mode)
        return {};
    auto size = mode->size();
    if (!output->isHorizontal())
        size.transpose();
    const auto scale = qMax(0.5, output->scale());
    return {qCeil(size.width() / scale), qCeil(size.height() / scale)};
}

QRect geometry(const OutputPtr &output)
{
    return {output->pos(), logicalSize(output)};
}

QList<OutputPtr> activeOutputs(const ConfigPtr &config)
{
    auto outputs = config->connectedOutputs().values();
    outputs.removeIf([](const OutputPtr &output) { return !output->isEnabled() || !output->currentMode(); });
    return outputs;
}

template<typename Capability = Output::Capability>
bool canDisable(const OutputPtr &output)
{
    if constexpr (requires { Capability::Disable; })
        return output->capabilities().testFlag(Capability::Disable);
    return true;
}

uint32_t priorityRank(const OutputPtr &output)
{
    // Certains écrans actifs sont encore sans priorité au démarrage de KWin.
    return output->priority() == 0 ? std::numeric_limits<uint32_t>::max() : output->priority();
}

void normalizePriorities(const ConfigPtr &config, const OutputPtr &primary = {})
{
    auto outputs = activeOutputs(config);
    const auto order = [&primary](const OutputPtr &output) {
        return std::tuple{output != primary, priorityRank(output), output->name()};
    };
    std::sort(outputs.begin(), outputs.end(), [&order](const OutputPtr &a, const OutputPtr &b) {
        return order(a) < order(b);
    });
    uint32_t priority = 1;
    for (const auto &output : outputs)
        output->setPriority(priority++);
}

QRect bounds(const QList<OutputPtr> &outputs)
{
    QRect rectangle;
    for (const auto &output : outputs)
        rectangle |= geometry(output);
    return rectangle;
}

void normalize(const ConfigPtr &config)
{
    const auto outputs = activeOutputs(config);
    const auto origin = bounds(outputs).topLeft();
    for (const auto &output : outputs)
        output->setPos(output->pos() - origin);
}

void shiftAdjacentOutputs(const ConfigPtr &config, const OutputPtr &changed, const QSize &oldSize)
{
    const auto difference = logicalSize(changed) - oldSize;
    const QRect oldGeometry(changed->pos(), oldSize);
    const auto outputs = activeOutputs(config);
    for (const auto &output : outputs) {
        if (output == changed || !output->isPositionable())
            continue;

        auto pos = output->pos();
        if (pos.x() > oldGeometry.right())
            pos.rx() += difference.width();
        if (pos.y() > oldGeometry.bottom())
            pos.ry() += difference.height();
        output->setPos(pos);
    }
}

bool sameOutput(const OutputPtr &a, const OutputPtr &b)
{
    return a && b && a->name() == b->name() && a->isConnected() && b->isConnected();
}

// Fusionne les réglages de l’écran dans le dernier état du compositeur.
void copyLayout(const ConfigPtr &target, const ConfigPtr &source)
{
    const auto outputs = target->connectedOutputs();
    for (const auto &output : outputs) {
        const auto saved = source->output(output->id());
        if (!sameOutput(output, saved))
            continue;
        if (output->mode(saved->currentModeId()))
            output->setCurrentModeId(saved->currentModeId());
        output->setScale(saved->scale());
        output->setPos(saved->pos());
        output->setEnabled(saved->isEnabled());
        output->setPriority(saved->isEnabled() ? priorityRank(saved) : 0);
    }
    normalizePriorities(target);
}

QVariantList describe(const ConfigPtr &config)
{
    if (!config)
        return {};

    auto outputs = config->connectedOutputs().values();
    std::sort(outputs.begin(), outputs.end(), [](const OutputPtr &a, const OutputPtr &b) {
        return a->name() < b->name();
    });

    QVariantList result;
    for (const auto &output : outputs) {
        auto modes = output->modes().values();
        std::sort(modes.begin(), modes.end(), [](const ModePtr &a, const ModePtr &b) {
            if (a->size().width() != b->size().width())
                return a->size().width() > b->size().width();
            if (a->size().height() != b->size().height())
                return a->size().height() > b->size().height();
            if (a->refreshRate() != b->refreshRate())
                return a->refreshRate() > b->refreshRate();
            return a->id() < b->id();
        });

        QVariantList modeList;
        for (const auto &mode : modes) {
            QString rate = QLocale().toString(mode->refreshRate(), 'f', 2);
            while (rate.endsWith(u'0'))
                rate.chop(1);
            if (rate.endsWith(QLocale().decimalPoint()))
                rate.chop(QLocale().decimalPoint().size());
            modeList.append(QVariantMap{
                {u"id"_s, mode->id()},
                {u"label"_s, QObject::tr("%1 × %2 · %3 Hz").arg(mode->size().width()).arg(mode->size().height()).arg(rate)},
            });
        }

        const auto size = logicalSize(output);
        const auto name = output->name();
        const auto model = output->model().trimmed();
        const auto label = model.isEmpty() || model == name ? name : u"%1 · %2"_s.arg(model, name);
        result.append(QVariantMap{
            {u"id"_s, output->id()}, {u"label"_s, label}, {u"name"_s, name},
            {u"enabled"_s, output->isEnabled()}, {u"canDisable"_s, canDisable(output)},
            {u"primary"_s, output->isEnabled() && output->priority() == 1},
            {u"priority"_s, output->priority()}, {u"positionable"_s, output->isPositionable()},
            {u"mode"_s, output->currentModeId()}, {u"modes"_s, modeList}, {u"scale"_s, output->scale()},
            {u"x"_s, output->pos().x()}, {u"y"_s, output->pos().y()},
            {u"width"_s, size.width()}, {u"height"_s, size.height()},
        });
    }
    return result;
}

int snapAxis(int start, int length, const QList<int> &edges, int distance)
{
    int best = distance + 1;
    int result = start;
    for (const int edge : edges) {
        for (const int offset : {0, length}) {
            const int delta = edge - start - offset;
            if (std::abs(delta) < best) {
                best = std::abs(delta);
                result = start + delta;
            }
        }
    }
    return result;
}
}

ScreenSettings::ScreenSettings(QObject *parent)
    : QObject(parent)
{
    m_countdown.setInterval(250);
    connect(&m_countdown, &QTimer::timeout, this, &ScreenSettings::updateCountdown);
    connect(KScreen::ConfigMonitor::instance(), &KScreen::ConfigMonitor::configurationChanged, this, [this] {
        if (!m_live || m_busy || m_preview)
            return;
        if (describe(m_live) == m_liveOutputs)
            return;

        const bool edited = dirty();
        setLive(m_live);
        if (edited)
            emit failed(tr("La configuration des écrans a changé. Les modifications en attente ont été réinitialisées."));
    });
    loadBackend();
}

ScreenSettings::~ScreenSettings()
{
    if (m_live)
        KScreen::ConfigMonitor::instance()->removeConfig(m_live);
}

void ScreenSettings::refresh()
{
    if (!m_busy && !m_preview && !dirty())
        loadBackend();
}

void ScreenSettings::loadBackend()
{
    if (m_loading)
        return;

    m_loading = true;
    auto *operation = new KScreen::GetConfigOperation(KScreen::GetConfigOperation::NoEDID, this);
    connect(operation, &KScreen::ConfigOperation::finished, this, [this, operation] {
        m_loading = false;
        if (!m_busy && !m_preview) {
            const auto config = operation->config();
            setLive(operation->hasError() || !config || !config->screen()
                ? KScreen::ConfigPtr{} : config);
        }
    });
}

void ScreenSettings::setLive(const KScreen::ConfigPtr &config)
{
    if (m_live != config) {
        auto *monitor = KScreen::ConfigMonitor::instance();
        if (m_live)
            monitor->removeConfig(m_live);
        m_live = config;
        if (m_live)
            monitor->addConfig(m_live);
    }
    m_ready = true;
    m_liveOutputs = describe(m_live);
    m_draft = m_live ? m_live->clone() : KScreen::ConfigPtr{};
    publishDraft();
}

void ScreenSettings::publishDraft()
{
    m_outputs = describe(m_draft);
    emit layoutChanged();
}

KScreen::OutputPtr ScreenSettings::editableOutput(int id) const
{
    if (!editable() || m_loading)
        return {};
    auto output = m_draft->output(id);
    return output && output->isConnected() ? output : KScreen::OutputPtr{};
}

void ScreenSettings::setEnabled(int id, bool enabled)
{
    const auto output = editableOutput(id);
    if (!output || output->isEnabled() == enabled)
        return;

    const auto active = activeOutputs(m_draft);
    if (!enabled) {
        if (!canDisable(output))
            return;
        if (active.size() <= 1) {
            emit failed(tr("Laissez au moins un écran actif."));
            return;
        }
    }

    if (enabled) {
        if (!output->currentMode()) {
            const auto preferred = output->preferredMode();
            if (!preferred)
                return;
            output->setCurrentModeId(preferred->id());
        }
        const auto area = bounds(active);
        output->setPos({area.isEmpty() ? 0 : area.right() + 1, area.top()});
    }
    output->setEnabled(enabled);
    output->setPriority(enabled ? active.size() + 1 : 0);
    normalizePriorities(m_draft);
    publishDraft();
}

void ScreenSettings::setPrimary(int id)
{
    const auto output = editableOutput(id);
    if (output && output->isEnabled() && output->priority() != 1) {
        normalizePriorities(m_draft, output);
        publishDraft();
    }
}

void ScreenSettings::setMode(int id, const QString &mode)
{
    const auto output = editableOutput(id);
    if (!output || !output->isEnabled() || !output->mode(mode) || output->currentModeId() == mode)
        return;

    const auto previous = logicalSize(output);
    output->setCurrentModeId(mode);
    shiftAdjacentOutputs(m_draft, output, previous);
    publishDraft();
}

void ScreenSettings::setScale(int id, double scale)
{
    const auto output = editableOutput(id);
    if (!output || !output->isEnabled() || !std::isfinite(scale) || scale < 0.5 || scale > 4.0
        || qFuzzyCompare(output->scale(), scale))
        return;

    const auto previous = logicalSize(output);
    output->setScale(scale);
    shiftAdjacentOutputs(m_draft, output, previous);
    publishDraft();
}

void ScreenSettings::moveOutput(int id, double x, double y, int snapDistance)
{
    const auto output = editableOutput(id);
    if (!output || !output->isPositionable() || !output->isEnabled() || !std::isfinite(x) || !std::isfinite(y))
        return;

    const auto outputs = activeOutputs(m_draft);
    if (outputs.size() <= 1)
        return;

    QList<int> horizontalEdges;
    QList<int> verticalEdges;
    for (const auto &other : outputs) {
        if (other == output)
            continue;

        const auto rectangle = geometry(other);
        horizontalEdges.append({rectangle.left(), rectangle.right() + 1});
        verticalEdges.append({rectangle.top(), rectangle.bottom() + 1});
    }

    const auto size = logicalSize(output);
    const int distance = qBound(0, snapDistance, 100);
    const int left = qRound(qBound(-double(PositionLimit), x, double(PositionLimit)));
    const int top = qRound(qBound(-double(PositionLimit), y, double(PositionLimit)));
    output->setPos({snapAxis(left, size.width(), horizontalEdges, distance),
                    snapAxis(top, size.height(), verticalEdges, distance)});
    publishDraft();
}

void ScreenSettings::reset()
{
    if (editable())
        setLive(m_live);
}

void ScreenSettings::apply()
{
    if (!editable() || m_loading || !dirty())
        return;
    if (describe(m_live) != m_liveOutputs) {
        setLive(m_live);
        emit failed(tr("La configuration des écrans a changé. Réessayez avec les écrans disponibles."));
        return;
    }

    auto requested = m_live->clone();
    copyLayout(requested, m_draft);
    normalize(requested);
    if (!KScreen::Config::canBeApplied(requested, requireEnabled)) {
        emit failed(tr("Cette disposition d’écrans ne peut pas être appliquée."));
        return;
    }

    m_rollback = m_live->clone();
    m_busy = true;
    emit transactionChanged();
    auto *operation = new KScreen::SetConfigOperation(requested, this);
    connect(operation, &KScreen::ConfigOperation::finished, this, [this, operation, requested] {
        m_busy = false;
        if (operation->hasError()) {
            qCWarning(screenLog) << operation->errorString();
            m_rollback.reset();
            emit transactionChanged();
            emit failed(tr("KScreen a refusé cette configuration d’écrans."));
            if (describe(m_live) != m_liveOutputs)
                setLive(m_live);
            return;
        }

        m_draft = requested;
        m_preview = true;
        m_deadline = QDeadlineTimer(ConfirmSeconds * 1000);
        updateCountdown();
        m_countdown.start();
        publishDraft();
        emit transactionChanged();
    });
}

void ScreenSettings::updateCountdown()
{
    m_secondsLeft = int((m_deadline.remainingTime() + 999) / 1000);
    emit countdownChanged();
    if (m_secondsLeft <= 0)
        revert();
}

void ScreenSettings::confirm()
{
    if (!m_preview)
        return;

    m_countdown.stop();
    m_rollback.reset();
    m_preview = false;
    setLive(m_live);
    loadBackend();
    emit transactionChanged();
}

void ScreenSettings::revert()
{
    if (!m_preview || m_busy)
        return;

    m_countdown.stop();
    m_preview = false;
    m_busy = true;
    emit transactionChanged();

    auto *get = new KScreen::GetConfigOperation(KScreen::GetConfigOperation::NoEDID, this);
    connect(get, &KScreen::ConfigOperation::finished, this, [this, get] {
        auto current = get->config();
        if (get->hasError() || !current || !current->screen())
            current = m_live;
        auto restore = current ? current->clone() : m_rollback->clone();
        copyLayout(restore, m_rollback);
        normalize(restore);
        if (!KScreen::Config::canBeApplied(restore, requireEnabled)) {
            emit failed(tr("Impossible de restaurer la disposition précédente avec les écrans disponibles."));
            finishRevert(current);
            return;
        }

        auto *operation = new KScreen::SetConfigOperation(restore, this);
        connect(operation, &KScreen::ConfigOperation::finished, this, [this, operation, current, restore] {
            if (operation->hasError()) {
                qCWarning(screenLog) << operation->errorString();
                emit failed(tr("KScreen n’a pas pu restaurer la disposition précédente."));
            }
            finishRevert(operation->hasError() ? current : restore);
        });
    });
}

void ScreenSettings::finishRevert(const KScreen::ConfigPtr &config)
{
    m_rollback.reset();
    m_busy = false;
    setLive(config);
    loadBackend();
    emit transactionChanged();
}
