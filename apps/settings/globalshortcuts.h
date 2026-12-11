#pragma once

#include <QKeySequence>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Raccourcis globaux de KWin et des applications, lus et modifiés par le
// service kglobalaccel, sans le module kcm_keys de KDE.
class GlobalShortcuts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Composants : { id, label }
    Q_PROPERTY(QVariantList components READ components NOTIFY componentsChanged)
    Q_PROPERTY(QString component READ component WRITE setComponent NOTIFY componentChanged)
    // Actions du composant choisi : { id, label, keys, custom }
    Q_PROPERTY(QVariantList actions READ actions NOTIFY actionsChanged)

public:
    explicit GlobalShortcuts(QObject *parent = nullptr);

    QVariantList components() const { return m_components; }
    QString component() const { return m_component; }
    QVariantList actions() const;

    void setComponent(const QString &component);

    Q_INVOKABLE void reload();
    // Touches actuelles d'une action, pour la liste « à connaître » ; vide
    Q_INVOKABLE QString keysFor(const QString &component, const QString &action) const;
    // Texte « portable » (Ctrl+Alt+K) ; vide : retire le raccourci
    Q_INVOKABLE void assign(const QString &action, const QString &sequence);
    Q_INVOKABLE void restoreDefault(const QString &action);

signals:
    void componentsChanged();
    void componentChanged();
    void actionsChanged();
    void failed(const QString &message);

private:
    struct Action {
        QString id;
        QString label;
        QString componentLabel;
        QList<QKeySequence> keys;
        QList<QKeySequence> defaultKeys;
    };

    void loadActions();
    void apply(const QString &action, const QList<QKeySequence> &keys);

    QVariantList m_components;
    QString m_component;
    QList<Action> m_actions;
};
