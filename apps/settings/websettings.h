#pragma once

#include <QObject>
#include <QVariantList>

// Les réglages de Nashi Web, depuis Réglages › Web : le moteur de recherche,
// garder ou non les connexions, et tout effacer. Gardés par WebLogic dans
// ~/.config/Nashi/NashiWeb.conf, lus par Nashi Web, la ligne et Nashi Core.
class WebSettings : public QObject
{
    Q_OBJECT
    // { id, label }
    Q_PROPERTY(QVariantList engines READ engines CONSTANT)
    Q_PROPERTY(QString searchEngine READ searchEngine NOTIFY changed)
    Q_PROPERTY(bool keepLogins READ keepLogins NOTIFY changed)

public:
    explicit WebSettings(QObject *parent = nullptr);

    QVariantList engines() const;
    QString searchEngine() const;
    bool keepLogins() const;

    Q_INVOKABLE void setSearchEngine(const QString &id);
    Q_INVOKABLE void setKeepLogins(bool keep);
    // Ferme Nashi Web s'il tourne, puis efface cookies, connexions et cache
    Q_INVOKABLE void clearData();

    // Où Nashi Web range son profil (données, cache)
    static QStringList dataFolders();

signals:
    void changed();
    // Les données sont effacées
    void cleared();

private:
    void removeData();
};
