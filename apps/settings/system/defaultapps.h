#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class DefaultApps : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList categories READ categories NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    explicit DefaultApps(QObject *parent = nullptr);

    QVariantList categories() const { return m_categories; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void select(const QString &category, const QString &desktopId);

signals:
    void changed();
    void failed(const QString &message);

private:
    QVariantList m_categories;
    bool m_busy = false;
};
