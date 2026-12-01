#pragma once

#include <QObject>
#include <QVariantList>
#include <QVector>

class KSystemClipboard;

class ClipboardHistory final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit ClipboardHistory(bool enabled, QObject *parent = nullptr);

    QVariantList entries() const;
    bool available() const;
    bool paused() const;
    void setPaused(bool paused);

    Q_INVOKABLE void restore(int id);
    Q_INVOKABLE void remove(int id);
    Q_INVOKABLE void clear();

signals:
    void entriesChanged();
    void pausedChanged();

private:
    struct Entry {
        int id;
        QString text;
    };

    void capture();
    void remember(const QString &text);
    int indexOf(int id) const;

    KSystemClipboard *m_clipboard = nullptr;
    QVector<Entry> m_entries;
    int m_nextId = 0;
    bool m_paused = false;
    bool m_capturing = false;
};
