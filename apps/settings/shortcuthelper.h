#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Raccourcis pour Réglages > Raccourcis : lecture / écriture du
// raccourci de la Library (fichier partagé avec le shell, qui
// l'applique aussitôt) et aide à la saisie des touches.
class ShortcutHelper : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Raccourci personnel, en texte « portable » (Ctrl+Alt+K) ; vide
    // par défaut
    Q_PROPERTY(
        QString launcherShortcut
        READ launcherShortcut
        WRITE setLauncherShortcut
        NOTIFY launcherShortcutChanged
    )

public:
    explicit ShortcutHelper(QObject *parent = nullptr);

    QString launcherShortcut() const;
    void setLauncherShortcut(const QString &shortcut);

    Q_INVOKABLE void resetLauncherShortcut();

    // Touches standard qui ouvrent aussi le lanceur (« Meta ou Alt+F1 »),
    // communes avec Plasma
    Q_INVOKABLE QString systemLauncherKeys() const;

    // Touche pressée (Keys.onPressed) -> « Ctrl+Alt+K ». Vide si seule
    // une touche de modification est enfoncée.
    Q_INVOKABLE QString sequenceFromKey(int key, int modifiers) const;

    // Texte à afficher (« Ctrl+Espace »)
    Q_INVOKABLE QString displayText(const QString &sequence) const;

    // Action qui utilise déjà ce raccourci (« Verrouiller la session —
    // KDE »), vide si libre ou s'il s'agit de la Library elle-même
    Q_INVOKABLE QString conflictFor(const QString &sequence) const;

signals:
    void launcherShortcutChanged();

private:
    QString m_launcherShortcut;
};
