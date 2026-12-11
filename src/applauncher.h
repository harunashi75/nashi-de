#pragma once

#include <QObject>
#include <QString>
#include <QDateTime>

class AppLauncher : public QObject
{
    Q_OBJECT

public:
    explicit AppLauncher(QObject *parent = nullptr);

    Q_INVOKABLE void launch(const QString &desktopId);
    Q_INVOKABLE void launchFirstAvailable(const QStringList &desktopIds);

    // Affiche / masque l'effet « Overview » de KWin (vue des espaces).
    Q_INVOKABLE void toggleOverview();

    // Ouvre Nashi Settings sur une page ("appearance", "display"…)
    Q_INVOKABLE void openSettings(const QString &page = QString());

    // Lance la mise à jour du système dans Nashi Terminal
    Q_INVOKABLE void updateSystem();

    // Ouvre l'assistant au premier lancement (nashi-settings --welcome)
    void openWelcome();

    // Ouvre un fichier ou un dossier avec l'application par défaut
    Q_INVOKABLE void openFile(const QString &path);

    // Capture d'écran par Nashi Capture, une fois la barre refermée :
    // « screen » (tout l'écran, enregistré), « region » ou « window »
    Q_INVOKABLE void capture(const QString &mode);

    // Extrait une archive à côté d'elle (nashi-archive --extract-here)
    Q_INVOKABLE void extractArchive(const QString &path);

    // Copie un texte (résultat d'un calcul) dans le presse-papiers
    Q_INVOKABLE void copyText(const QString &text);

    // Masque toutes les fenêtres (« Afficher le bureau » de KWin)
    Q_INVOKABLE void showDesktop();

    Q_INVOKABLE int launchCount(
        const QString &desktopId
    ) const;

    Q_INVOKABLE QDateTime lastUsed(
        const QString &desktopId
    ) const;

signals:
    void applicationLaunched(const QString &desktopId);

private:
    void recordLaunch(const QString &desktopId);
};