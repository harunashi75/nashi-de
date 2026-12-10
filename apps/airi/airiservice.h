#pragma once

#include "assistant.h"

#include <QObject>
#include <QVariantMap>

// Airi sur D-Bus (org.nashi.Airi, /org/nashi/Airi), pour la barre
// « Demande » et le reste du bureau
class AiriService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Airi")

public:
    static constexpr auto Name = "org.nashi.Airi";
    static constexpr auto Path = "/org/nashi/Airi";

    explicit AiriService(Assistant *assistant, QObject *parent = nullptr);

public slots:
    // reply : la réponse ; awaiting : Airi attend un « oui » ou un
    // choix ; opened : une fenêtre vient d'être ouverte
    QVariantMap Ask(const QString &text);
    void Show();

signals:
    Q_SCRIPTABLE void showRequested();

private:
    Assistant *m_assistant;
};
