#pragma once

#include "assistant.h"

#include <QDBusContext>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

// Airi sur D-Bus (org.nashi.Airi, /org/nashi/Airi), pour la barre
// « Demande ». Elle agit par Nashi Core en confiance : seul le bureau
// (« desktop » : ses exécutables) peut lui confier une phrase, sinon un autre
// programme lui ferait dire « oui » à sa place.
class AiriService : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Airi")

public:
    static constexpr auto Name = "org.nashi.Airi";
    static constexpr auto Path = "/org/nashi/Airi";

    explicit AiriService(Assistant *assistant, const QStringList &desktop = {}, QObject *parent = nullptr);

public slots:
    // reply : la réponse ; awaiting : Airi attend un « oui » ou un
    // choix ; opened : une fenêtre vient d'être ouverte
    QVariantMap Ask(const QString &text);
    void Show();

signals:
    Q_SCRIPTABLE void showRequested();

private:
    Assistant *m_assistant;
    QStringList m_desktop;
};
