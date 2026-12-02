#pragma once

#include <QByteArray>
#include <QObject>
#include <QSocketNotifier>
#include <QTemporaryFile>

class PtySession final : public QObject
{
    Q_OBJECT

public:
    explicit PtySession(QObject *parent = nullptr);
    ~PtySession() override;

    bool start(const QString &directory, const QString &preferredShell = {});
    static QString resolveShell(const QString &preferredShell = {});
    QString shellName() const { return m_shellName; }
    bool running() const { return m_pid > 0; }
    // Vrai quand un programme autre que le shell occupe le terminal
    bool busy() const { return foregroundProcess() > 0; }
    int foregroundProcess() const;
    bool hasJobs() const;
    bool terminateForeground(int expectedGroup);
    QString currentDirectory() const;

    void write(const QByteArray &bytes);
    void resize(int columns, int rows);

signals:
    void data(const QByteArray &bytes);
    void finished();

private:
    void readable();
    void flushWrites();
    void reap();

    int m_fd = -1;
    int m_pid = -1;
    int m_columns = 100;
    int m_rows = 30;
    QSocketNotifier *m_notifier = nullptr;
    QSocketNotifier *m_writeNotifier = nullptr;
    QByteArray m_pending;
    QString m_shellName;
    QTemporaryFile m_bashRc;
};
