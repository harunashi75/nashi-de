#ifndef WORKSPACECONTROL_H
#define WORKSPACECONTROL_H

#include <QObject>
#include <QStringList>
#include <QVariantMap>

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
    // Noms affichés des espaces (« Espace 2 » quand KWin n'en a pas donné)
    Q_PROPERTY(QStringList names READ names NOTIFY namesChanged)
    Q_PROPERTY(QString currentName READ currentName NOTIFY namesChanged)
    Q_PROPERTY(int count READ count NOTIFY desktopsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentChanged)

public:
    explicit WorkspaceControl(QObject *parent = nullptr);

    QStringList desktopIds() const;
    QStringList names() const;
    QString currentName() const;
    int count() const;

    // Nom à montrer : celui de KWin, ou « Espace N » s'il est vide ou
    // reste le « Desktop N » d'origine
    static QString displayName(const QString &name, int index);
    int currentIndex() const;

    Q_INVOKABLE void activate(int index);

    // Ajoute un espace de travail après le dernier
    Q_INVOKABLE void add();

    // Crée un espace, nommé s'il y a un nom, et s'y rend
    Q_INVOKABLE void create(const QString &name);

    Q_INVOKABLE void rename(int index, const QString &name);

    // Retire un espace de travail (jamais le dernier)
    Q_INVOKABLE void remove(int index);

    // Bureau suivant, en revenant au premier après le dernier
    Q_INVOKABLE void next();

signals:
    void desktopsChanged();
    void namesChanged();
    void currentChanged();

private slots:
    // Signaux de KWin (leur argument ne sert pas : on relit tout)
    void onDesktopChanged(const QString &id);
    void onCountChanged(uint count);

private:
    void refresh();
    void createDesktop(const QString &name);
    void applyProperties(const QVariantMap &properties);

    QStringList m_desktopIds;
    QStringList m_names;
    bool m_activateNew = false;
    QString m_currentId;

    // Ignore les réponses d'une relecture dépassée
    quint64 m_generation = 0;
};

#endif
