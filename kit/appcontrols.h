#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Une app déclare ses propres contrôles pour l'interface éphémère du bureau
// (Calme, ui/EphemeralWindow.qml). Elle ne dessine rien : elle décrit ce
// qu'elle sait régler avec le même vocabulaire que les capacités de Nashi Core
// (src/core/controls.h : level, switch, choice, list, info) et le bureau le
// dessine, le temps qu'on en a besoin.
//
// Publié sur D-Bus (org.nashi.Controls.<instance>, interface org.nashi.Controls) :
// Name, Title, Active et Parts (du JSON, lu à la demande, rien n'est poussé)
// et la méthode Activate(kind, value). Chaque « kind » de « parts » est propre
// à l'app : le bureau le renvoie tel quel à Activate, jamais à autre chose
// que cette app. Seul « control » (ouvrir un autre contrôle du bureau) garde
// son sens.
//
//   AppControls {
//       name: "lecture"
//       title: qsTr("Lecture")
//       parts: [{ type: "level", id: "position", label: "Position", value: 40,
//                 text: "1:20 / 3:00", set: "seek" }]
//       onActivated: (kind, value) => { if (kind === "seek") … }
//   }
class AppControls : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Le nom du contrôle (« lecture », « page »). Un nom que le bureau connaît
    // déjà ajoute ces parties à celles qu'il montre
    Q_PROPERTY(QString name MEMBER m_name NOTIFY changed)
    Q_PROPERTY(QString title MEMBER m_title NOTIFY changed)
    // Les parties, dans l'ordre où les dessiner ; vide : rien à montrer
    Q_PROPERTY(QVariantList parts MEMBER m_parts NOTIFY changed)
    // L'app est celle qu'on regarde : si deux fenêtres déclarent le même
    // contrôle, le bureau montre celle-ci
    Q_PROPERTY(bool active MEMBER m_active NOTIFY changed)

public:
    explicit AppControls(QObject *parent = nullptr);
    ~AppControls() override;

    QString name() const { return m_name; }
    QString title() const { return m_title; }
    bool active() const { return m_active; }
    // Les parties en JSON, comme le bureau les lit
    QByteArray json() const;

    static constexpr auto ServicePrefix = "org.nashi.Controls.";
    static constexpr auto PathPrefix = "/org/nashi/Controls/";
    static constexpr auto Interface = "org.nashi.Controls";

signals:
    void changed();
    // Un geste du bureau : le « kind » déclaré dans les parties, et sa valeur
    void activated(const QString &kind, const QString &value);

private:
    QString m_name;
    QString m_title;
    QVariantList m_parts;
    bool m_active = false;
    QString m_service;
    QString m_path;
};
