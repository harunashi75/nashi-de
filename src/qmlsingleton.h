#pragma once

#include <QJSEngine>
#include <QQmlEngine>

// Instance d'un singleton QML créée par main() et non par le moteur
// QML : les objets du shell dépendent les uns des autres
// (TaskManager <-> KWinBridge, NotificationService -> manager…) et
// doivent exister avant le chargement de l'interface.
//
// S'utilise comme base d'une déclaration « étrangère » (QML_FOREIGN),
// voir qmlsingletons.h. Qt appelle alors create() au lieu de
// construire sa propre instance.
template<typename T>
class QmlSingleton
{
public:
    // Appelé par le moteur QML au premier usage du singleton
    static T *create(QQmlEngine *, QJSEngine *)
    {
        Q_ASSERT_X(
            s_instance,
            "QmlSingleton::create",
            "setInstance() doit être appelé avant de charger le QML"
        );

        // L'objet appartient à main(), pas au moteur QML
        QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);

        return s_instance;
    }

    static void setInstance(T *instance)
    {
        s_instance = instance;
    }

private:
    static inline T *s_instance = nullptr;
};
