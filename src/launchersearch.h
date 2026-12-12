#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <atomic>
#include <memory>
#include <optional>

// Recherche du lanceur au-delà des applications : calculs et fichiers.
// Les actions système sont décrites en QML (Launcher.qml), qui connaît
// déjà PowerControl, ThemeManager…
class LauncherSearch : public QObject
{
    Q_OBJECT

    // Fichiers trouvés pour la dernière recherche : { name, path, folder }
    Q_PROPERTY(QVariantList files READ files NOTIFY filesChanged)
    Q_PROPERTY(bool searchingFiles READ searchingFiles NOTIFY filesChanged)

public:
    explicit LauncherSearch(QObject *parent = nullptr);

    QVariantList files() const { return m_files; }
    bool searchingFiles() const { return m_searching; }

    // Résultat mis en forme (« 1 234,5 »), vide si le texte n'est pas un
    // calcul : un nombre seul ou un mot ne comptent pas
    Q_INVOKABLE QString calculate(const QString &text) const;

    // Cherche en arrière-plan ; « files » change à la fin.
    // Texte vide ou trop court : vide la liste.
    Q_INVOKABLE void searchFiles(const QString &text);

    // Évalue une expression : + - * / % ^, parenthèses, virgule
    // décimale, pi, e, sqrt, sin, cos, tan, ln, log, abs, round
    static std::optional<double> evaluate(const QString &expression);
    // « combien font 12 fois 4 » → « 12*4 » : les mots d'un calcul en signes
    static QString spoken(const QString &text);

    // Fichiers dont le nom contient query : récents (liste XDG) d'abord,
    // puis le dossier racine parcouru en largeur, sans les dossiers
    // cachés ni les dossiers de compilation. Au plus limit résultats.
    static QStringList findFiles(const QString &root, const QString &recentList,
        const QString &query, int limit);

signals:
    void filesChanged();

private:
    QVariantList m_files;
    bool m_searching = false;
    // Dernière recherche demandée, lue aussi par le fil de recherche
    std::shared_ptr<std::atomic<quint64>> m_latest = std::make_shared<std::atomic<quint64>>(0);
};
