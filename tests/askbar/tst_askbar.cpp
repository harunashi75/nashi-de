// Tests de l'interface : la vraie barre « Demande » (ui/AskBar.qml), avec les
// vrais IntentEngine et NashiCore, et de faux objets du bureau (fakes.h).
// Les cas sont dans tst_askbar.qml.

#include "fakes.h"

#include <QQmlEngine>
#include <QStandardPaths>
#include <QtQml/qqmlextensionplugin.h>
#include <QtQuickTest/quicktest.h>

Q_IMPORT_QML_PLUGIN(NashiKitPlugin)

using namespace Qt::StringLiterals;

namespace {

// Une capacité de test : ses réponses dans la barre, et ce qu'elle fait noté
// dans TestLog
Core::Capability capability(const QString &id, const QStringList &kinds, const QStringList &sensitive,
                            const QString &title)
{
    Core::Capability result;
    result.id = id;
    result.title = id;
    result.kinds = kinds;
    result.sensitive = sensitive;
    result.answer = [title](const Intent &intent) {
        return QVariantList { QVariantMap {
            { u"glyph"_s, u"action-run"_s },
            { u"title"_s, title.arg(intent.value) },
            { u"subtitle"_s, u"Test"_s },
            { u"kind"_s, intent.kind },
            { u"value"_s, intent.value },
            { u"ui"_s, QString() },
        } };
    };
    result.run = [](const Intent &intent) {
        TestLog::add(u"Core %1 %2"_s.arg(intent.kind, intent.value).trimmed());
        return ActionResult { u"fait"_s };
    };
    return result;
}

}

class Setup : public QObject
{
    Q_OBJECT

public:
    Setup()
        : m_core(&m_engine)
    {
        m_core.add(capability(u"audio"_s, { u"volume"_s, u"volume."_s }, {}, u"Volume à %1 %"_s));
        m_core.add(capability(u"session"_s, { u"session."_s }, { u"session.reboot"_s }, u"Session %1"_s));
        m_core.add(capability(u"bluetooth"_s, { u"bluetooth."_s }, {}, u"Bluetooth %1"_s));
        // Sensible pour le test seulement : la vraie luminosité ne demande rien
        m_core.add(capability(u"screen"_s, { u"brightness"_s }, { u"brightness"_s }, u"Luminosité à %1 %"_s));
    }

public slots:
    void applicationAvailable()
    {
        // Thème et réglages de NashiKit : dans un dossier de test
        QStandardPaths::setTestModeEnabled(true);
    }

    void qmlEngineAvailable(QQmlEngine *)
    {
        IntentEngineSingleton::setInstance(&m_engine);
        NashiCoreSingleton::setInstance(&m_core);
    }

private:
    IntentEngine m_engine;
    Core::NashiCore m_core;
};

QUICK_TEST_MAIN_WITH_SETUP(askbar, Setup)

#include "tst_askbar.moc"
