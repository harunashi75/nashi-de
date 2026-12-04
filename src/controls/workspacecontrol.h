#ifndef WORKSPACECONTROL_H
#define WORKSPACECONTROL_H

#include <QObject>
#include <QStringList>

class QDBusPendingCallWatcher;

// Bureaux virtuels de KWin, pour les pastilles « ● ○ ○ » de la barre
// du haut.
//
// Passe par l'interface D-Bus org.kde.KWin.VirtualDesktopManager. Sans
// KWin (ou avec une version qui ne l'expose pas), count reste à 0 et
// l'interface masque simplement les pastilles.
class WorkspaceControl : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QStringList desktopIds READ desktopIds NOTIFY desktopsChanged)
    Q_PROPERTY(int count READ count NOTIFY desktopsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentChanged)

public:
    explicit WorkspaceControl(QObject *parent = nullptr);

    QStringList desktopIds() const;
    int count() const;
    int currentIndex() const;

    Q_INVOKABLE void activate(int index);

    // Ajoute un espace de travail après le dernier
    Q_INVOKABLE void add();

    // Retire un espace de travail (jamais le dernier)
    Q_INVOKABLE void remove(int index);

    // Bureau suivant, en revenant au premier après le dernier
    Q_INVOKABLE void next();

signals:
    void desktopsChanged();
    void currentChanged();

private slots:
    // Signaux de KWin (leur argument ne sert pas : on relit tout)
    void onDesktopChanged(const QString &id);
    void onCountChanged(uint count);

private:
    void refresh();
    void applyProperties(const QVariantMap &properties);

    QStringList m_desktopIds;
    QString m_currentId;

    // Ignore les réponses d'une relecture dépassée
    quint64 m_generation = 0;
};

#endif
