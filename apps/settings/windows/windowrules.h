#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Règles de fenêtres de KWin (kwinrulesrc), en version simple : une
// application et quelques comportements. Les autres réglages d'une règle
// (faite dans Plasma par exemple) sont gardés tels quels.
class WindowRules : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // { id, description, app, appName, above, maximize, fullscreen,
    //   noborder, skiptaskbar, desktop } ; desktop = id d'espace ou ""
    Q_PROPERTY(QVariantList rules READ rules NOTIFY rulesChanged)
    // Applications installées : { id, name } (id = classe de la fenêtre)
    Q_PROPERTY(QVariantList applications READ applications CONSTANT)
    // Espaces de travail : { id, label }
    Q_PROPERTY(QVariantList desktops READ desktops NOTIFY rulesChanged)

public:
    explicit WindowRules(QObject *parent = nullptr);

    QVariantList rules() const { return m_rules; }
    QVariantList applications() const;
    QVariantList desktops() const { return m_desktops; }

    // Crée la règle (id vide) ou la met à jour ; renvoie son id
    Q_INVOKABLE QString save(const QVariantMap &rule);
    Q_INVOKABLE void remove(const QString &id);

    void setApplyToKWin(bool apply) { m_applyToKWin = apply; }

signals:
    void rulesChanged();

private:
    void load();
    void reconfigure() const;
    QString applicationName(const QString &id) const;

    QVariantList m_rules;
    QVariantList m_desktops;
    mutable QVariantList m_applications;
    bool m_applyToKWin = true;
};
