#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

// Fenêtres ouvertes, pour le dock et le sélecteur de fenêtres.
//
// La liste arrive du pont KWin (setWindows) ; les actions demandées
// par l'interface repartent vers lui (windowCommandRequested). Aucun
// accès D-Bus ici : voir services/kwinbridge.h.
class TaskManager : public QObject
{
    Q_OBJECT
    // Pour Airi, sur org.nashi.Desktop /Windows
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Windows")

    Q_PROPERTY(
        QVariantList windows
        READ windows
        NOTIFY windowsChanged
    )

public:
    explicit TaskManager(QObject *parent = nullptr);

    QVariantList windows() const;

    Q_INVOKABLE void updateWindows();

    // Met la fenêtre au premier plan (la restaure si elle est réduite)
    Q_INVOKABLE void toggleWindow(
        const QString &internalId
    );

    Q_INVOKABLE void minimizeWindow(
        const QString &internalId
    );

    Q_INVOKABLE void restoreWindow(
        const QString &internalId
    );

    Q_INVOKABLE void closeWindow(
        const QString &internalId
    );

    Q_INVOKABLE void moveWindow(const QString &internalId, const QString &desktop);

    // Donne le clavier à la barre « Demande » de cet écran, puis le rend à
    // la fenêtre qui l'avait
    Q_INVOKABLE void focusAsk(const QString &screen);
    Q_INVOKABLE void releaseAsk();

    Q_INVOKABLE bool isAppRunning(
        const QString &desktopId
    ) const;

    Q_INVOKABLE bool isAppActive(
        const QString &desktopId
    ) const;

    Q_INVOKABLE QString windowForApp(
        const QString &desktopId
    ) const;

    Q_INVOKABLE QVariantList windowsForApp(
        const QString &desktopId
    ) const;

public slots:
    void setWindows(const QVariantList &windows);

    // Exportés sur D-Bus : fenêtres ouvertes d'une application, et
    // demande de les fermer (comme un clic sur la croix)
    Q_SCRIPTABLE int Count(const QString &desktopId) const;
    Q_SCRIPTABLE int Close(const QString &desktopId);
    // Une application Nashi confie à la barre « Demande » ce qui a été tapé
    // hors d'un champ de saisie
    Q_SCRIPTABLE void Ask(const QString &text) { emit askTyped(text); }

signals:
    void windowsChanged();
    void windowMoveRequested(const QString &internalId, const QString &desktop);

    // action : "minimize", "restore" ou "close"
    void askTyped(const QString &text);
    void askFocusRequested(const QString &action, const QString &screen);

    void windowCommandRequested(
        const QString &action,
        const QString &internalId
    );

private:
    QVariantList m_windows;
};
