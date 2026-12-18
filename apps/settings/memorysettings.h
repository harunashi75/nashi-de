#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QVariantList>

// Réglages › Mémoire : ce dont Nashi se souvient (src/core/memory.h). La
// mémoire vit dans le bureau ; cette page lit ce qu'il a écrit et lui demande
// les changements par Nashi Core (org.nashi.Core), comme la ligne le ferait :
// « ne retiens rien », « reprends la mémoire », « oublie tout ».
class MemorySettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(int keepDays READ keepDays NOTIFY changed)
    // { id, label } pour le choix de la durée
    Q_PROPERTY(QVariantList durations READ durations CONSTANT)
    // Combien de choses sont retenues, et depuis quand (« 12 déc. »)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QString since READ since NOTIFY changed)
    // La dernière demande a échoué (bureau absent…) : sa raison
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit MemorySettings(const QString &path, QObject *parent = nullptr);

    static QString defaultPath();

    bool paused() const { return m_paused; }
    int keepDays() const { return m_keepDays; }
    QVariantList durations() const;
    int count() const { return m_count; }
    QString since() const;
    QString error() const { return m_error; }

    Q_INVOKABLE void setPaused(bool paused);
    Q_INVOKABLE void setKeepDays(int days);
    Q_INVOKABLE void forgetAll();

signals:
    void changed();
    void errorChanged();
    // « oublie tout » est fait
    void forgotten();

private:
    void reload();
    void ask(const QString &kind, const QString &value, std::function<void()> done = {});

    QString m_path;
    QFileSystemWatcher m_watcher;
    bool m_paused = false;
    int m_keepDays = 90;
    int m_count = 0;
    QDateTime m_oldest;
    QString m_error;
};
