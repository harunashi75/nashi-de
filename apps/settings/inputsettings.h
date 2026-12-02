#pragma once

#include <KConfigWatcher>

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class InputSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList layouts READ layouts NOTIFY keyboardChanged)
    Q_PROPERTY(QVariantList variants READ variants NOTIFY keyboardChanged)
    Q_PROPERTY(QString layout READ layout NOTIFY keyboardChanged)
    Q_PROPERTY(QString variant READ variant NOTIFY keyboardChanged)
    Q_PROPERTY(QVariantList pointers READ pointers NOTIFY pointersChanged)
    Q_PROPERTY(bool pointersReady READ pointersReady NOTIFY pointersChanged)
    Q_PROPERTY(bool pointersAvailable READ pointersAvailable NOTIFY pointersChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit InputSettings(QObject *parent = nullptr);

    QVariantList layouts() const;
    QVariantList variants() const;
    QString layout() const { return m_layout; }
    QString variant() const { return m_variant; }
    QVariantList pointers() const { return m_pointers; }
    bool pointersReady() const { return m_pointersReady; }
    bool pointersAvailable() const { return m_pointersAvailable; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void setLayout(const QString &layout);
    Q_INVOKABLE void setVariant(const QString &variant);
    Q_INVOKABLE void setPointerProperty(const QString &id, const QString &property, const QVariant &value);

signals:
    void keyboardChanged();
    void pointersChanged();
    void busyChanged();
    void failed(const QString &message);

private slots:
    void refreshPointers();

private:
    void readKeyboard();
    void saveKeyboard(const QString &layout, const QString &variant);
    void updatePointers(QVariantList devices, bool available);

    QVariantList m_layouts;
    QHash<QString, QVariantList> m_variants;
    QString m_layout;
    QString m_variant;
    KConfigWatcher::Ptr m_keyboardWatcher;
    QVariantList m_pointers;
    quint64 m_pointerRefresh = 0;
    bool m_pointersReady = false;
    bool m_pointersAvailable = false;
    bool m_busy = false;
};
