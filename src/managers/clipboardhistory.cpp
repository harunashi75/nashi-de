#include "clipboardhistory.h"

#include <KSystemClipboard>

#include <QMimeData>
#include <QScopedValueRollback>
#include <limits>

namespace {
constexpr int MaxEntries = 25;
constexpr qsizetype MaxTextLength = 64 * 1024;

bool concealed(const QMimeData *mime)
{
    return mime->hasFormat(QStringLiteral("x-kde-passwordManagerHint"))
        || mime->hasFormat(QStringLiteral("application/x-kde-passwordManagerHint"))
        || mime->hasFormat(QStringLiteral("application/x-nspasteboard-concealed-type"));
}
}

ClipboardHistory::ClipboardHistory(bool enabled, QObject *parent)
    : QObject(parent)
{
    if (!enabled)
        return;

    m_clipboard = KSystemClipboard::instance();
    if (!m_clipboard)
        return;

    connect(m_clipboard, &KSystemClipboard::changed, this, [this](QClipboard::Mode mode) {
        if (mode == QClipboard::Clipboard)
            capture();
    }, Qt::QueuedConnection);
}

QVariantList ClipboardHistory::entries() const
{
    QVariantList result;
    result.reserve(m_entries.size());
    for (const auto &entry : m_entries) {
        QString preview = entry.text.first(qMin<qsizetype>(180, entry.text.size())).simplified();
        if (entry.text.size() > 180)
            preview += QChar(0x2026);
        result.append(QVariantMap {
            { QStringLiteral("id"), entry.id },
            { QStringLiteral("preview"), preview },
        });
    }
    return result;
}

bool ClipboardHistory::available() const { return m_clipboard != nullptr; }
bool ClipboardHistory::paused() const { return m_paused; }

void ClipboardHistory::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    emit pausedChanged();
}

void ClipboardHistory::capture()
{
    if (m_paused || m_capturing)
        return;
    QScopedValueRollback capturing(m_capturing, true);
    const auto *mime = m_clipboard->mimeData(QClipboard::Clipboard);
    if (!mime || concealed(mime) || !mime->hasText())
        return;

    const QString text = mime->text();
    if (!m_paused && !text.isEmpty() && text.size() <= MaxTextLength && !text.trimmed().isEmpty())
        remember(text);
}

void ClipboardHistory::remember(const QString &text)
{
    if (!m_entries.isEmpty() && m_entries.first().text == text)
        return;

    for (qsizetype index = 1; index < m_entries.size(); ++index) {
        if (m_entries[index].text == text) {
            m_entries.move(index, 0);
            emit entriesChanged();
            return;
        }
    }

    if (m_nextId == std::numeric_limits<int>::max()) {
        m_nextId = 0;
        for (auto &entry : m_entries)
            entry.id = ++m_nextId;
    }
    m_entries.prepend({ ++m_nextId, text });
    if (m_entries.size() > MaxEntries)
        m_entries.removeLast();
    emit entriesChanged();
}

int ClipboardHistory::indexOf(int id) const
{
    for (int index = 0; index < m_entries.size(); ++index) {
        if (m_entries.at(index).id == id)
            return index;
    }
    return -1;
}

void ClipboardHistory::restore(int id)
{
    const int index = indexOf(id);
    if (!m_clipboard || index < 0)
        return;

    const QString text = m_entries.at(index).text;
    auto *data = new QMimeData;
    data->setText(text);
    remember(text);
    m_clipboard->setMimeData(data, QClipboard::Clipboard);
}

void ClipboardHistory::remove(int id)
{
    const int index = indexOf(id);
    if (index < 0)
        return;
    m_entries.removeAt(index);
    emit entriesChanged();
}

void ClipboardHistory::clear()
{
    if (m_entries.isEmpty())
        return;
    m_entries.clear();
    emit entriesChanged();
}
