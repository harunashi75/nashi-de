#include "storecapabilities.h"

#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

QVariantMap app(const QString &id, const QString &name, bool installed = false, bool busy = false)
{
    return { { u"id"_s, id }, { u"name"_s, name }, { u"kind"_s, u"navigateur"_s }, { u"sourceLabel"_s, u"Flathub"_s },
             { u"size"_s, u"98 Mo"_s }, { u"installed"_s, installed }, { u"busy"_s, busy }, { u"update"_s, false } };
}

}

// La ligne et le Store : un faux Store, des demandes, ce qui est fait
class StoreCapabilitiesTest : public QObject
{
    Q_OBJECT

    QHash<QString, QVariantMap> m_apps;
    // Ce que l'AUR a, dans l'ordre où le Store le donnerait
    QList<QVariantMap> m_aur;
    bool m_up = true;
    QStringList m_done;

    StoreCapabilities::Sources sources()
    {
        return {
            .find = [this](const QString &query, int limit, bool) -> std::optional<QVariantList> {
                if (!m_up)
                    return std::nullopt;
                QVariantList rows;
                const QString q = query.toLower();
                for (const QVariantMap &a : std::as_const(m_apps)) {
                    const QString name = a.value(u"name"_s).toString().toLower();
                    const bool browser = q.contains(u"navigateur"_s);
                    if (browser || name.contains(q)) {
                        QVariantMap row = a;
                        row.insert(u"exact"_s, name == q);
                        rows.append(row);
                    }
                }
                return rows.mid(0, limit);
            },
            .findAur = [this](const QString &query, int limit) -> std::optional<QVariantList> {
                if (!m_up)
                    return std::nullopt;
                QVariantList rows;
                const QString q = query.toLower();
                for (const QVariantMap &a : std::as_const(m_aur)) {
                    if (a.value(u"name"_s).toString().startsWith(q))
                        rows.append(a);
                }
                if (rows.size() == 1) {
                    QVariantMap row = rows.first().toMap();
                    row.insert(u"exact"_s, row.value(u"name"_s).toString() == q);
                    rows.first() = row;
                }
                return rows.mid(0, limit);
            },
            .details = [this](const QString &id) {
                for (const QVariantMap &a : std::as_const(m_aur)) {
                    if (a.value(u"id"_s) == id)
                        return a;
                }
                return m_apps.value(id);
            },
            .install = [this](const QString &id, const QString &) { m_done << u"install "_s + id; return true; },
            .remove = [this](const QString &id) { m_done << u"remove "_s + id; return true; },
            .update = [this](const QString &id) { m_done << u"update "_s + id; return true; },
            .cancel = [this](const QString &id) { m_done << u"cancel "_s + id; },
            .updateAll = [this]() -> std::optional<int> {
                if (!m_up)
                    return std::nullopt;
                m_done << u"update all"_s;
                return 2;
            },
            .sets = [] { return QVariantList { QVariantMap { { u"id"_s, u"play"_s }, { u"name"_s, u"Jouer"_s }, { u"missing"_s, 2 } } }; },
            .installSet = [this](const QString &set) { m_done << u"set "_s + set; return 2; },
            .systemUpdates = [] { return 34; },
            .updateSystem = [this] { m_done << u"system"_s; return true; },
            .show = [this](const QString &page, const QString &id, const QString &query) {
                m_done << u"show "_s + page + u' ' + id + u' ' + query;
            },
            .wake = [this] { m_done << u"wake"_s; },
        };
    }

private slots:
    void init()
    {
        m_up = true;
        m_done.clear();
        m_aur.clear();
        m_apps = {
            { u"org.mozilla.firefox"_s, app(u"org.mozilla.firefox"_s, u"Firefox"_s) },
            { u"com.brave.Browser"_s, app(u"com.brave.Browser"_s, u"Brave"_s) },
            { u"org.videolan.VLC"_s, app(u"org.videolan.VLC"_s, u"VLC"_s, true) },
        };
    }

    void installsByName()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const ActionResult result = core.run({ u"store.install"_s, u"Firefox"_s });
        QVERIFY(!result.failed);
        QCOMPARE(m_done, QStringList { u"install org.mozilla.firefox"_s });
        QVERIFY(result.message.contains(u"Firefox"_s));
        QVERIFY(result.message.contains(u"Flathub"_s));
        // « annule » le retire (ou arrête l'installation)
        QCOMPARE(result.undoKind, u"store.remove.id"_s);
        QCOMPARE(result.undoValue, u"org.mozilla.firefox"_s);
    }

    void aWishAsksWhichOne()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const ActionResult result = core.run({ u"store.install"_s, u"un navigateur"_s });
        QVERIFY(!result.failed);
        QVERIFY(m_done.isEmpty());
        QCOMPARE(result.choiceKind, u"store.install.id"_s);
        QCOMPARE(result.choices.size(), 3);
        // Le choix fait, il s'installe
        QVERIFY(!core.run({ u"store.install.id"_s, u"com.brave.Browser"_s }).failed);
        QCOMPARE(m_done, QStringList { u"install com.brave.Browser"_s });
    }

    void alreadyThereOrUnknown()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const ActionResult there = core.run({ u"store.install"_s, u"VLC"_s });
        QVERIFY(!there.failed);
        QVERIFY(there.message.contains(u"déjà"_s));
        QVERIFY(core.run({ u"store.install"_s, u"zorglub"_s }).failed);
        QVERIFY(m_done.isEmpty());
        // Le Store ne répond pas
        m_up = false;
        QVERIFY(core.run({ u"store.install"_s, u"Firefox"_s }).failed);
        QVERIFY(core.run({ u"store.update"_s, {} }).failed);
    }

    void aurWarnsFirst()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const auto aurApp = [](const QString &name) {
            QVariantMap a = app(u"aur:"_s + name, name);
            a.insert(u"sourceLabel"_s, u"AUR"_s);
            a.insert(u"size"_s, QString());
            a.insert(u"aur"_s, true);
            return a;
        };
        m_aur = { aurApp(u"ventoy-bin"_s), aurApp(u"ventoy"_s) };

        // Deux variantes : laquelle ?
        const ActionResult which = core.run({ u"store.install"_s, u"ventoy"_s });
        QVERIFY(!which.failed);
        QCOMPARE(which.choiceKind, u"store.install.id"_s);
        QCOMPARE(which.choices.size(), 2);
        QVERIFY(which.choices.first().second.contains(u"AUR"_s));

        // Choisie (ou nommée exactement) : d'abord l'avertissement, rien d'installé
        m_aur = { aurApp(u"ventoy-bin"_s) };
        const ActionResult warning = core.run({ u"store.install"_s, u"ventoy-bin"_s });
        QVERIFY(!warning.failed);
        QVERIFY(m_done.isEmpty());
        QVERIFY(warning.message.contains(u"AUR"_s));
        QCOMPARE(warning.choiceKind, u"store.aur"_s);
        QCOMPARE(warning.choices.size(), 2);
        QCOMPARE(warning.choices.at(0).first, u"install:aur:ventoy-bin"_s);
        QCOMPARE(warning.choices.at(1).first, u"recipe:aur:ventoy-bin"_s);

        // « lis la recette » : la fiche, recette dépliée
        const ActionResult recipe = core.run({ u"store.aur"_s, u"recipe:aur:ventoy-bin"_s });
        QVERIFY(recipe.opened);
        QCOMPARE(m_done, QStringList { u"show recipe aur:ventoy-bin "_s });

        // « installe quand même »
        m_done.clear();
        const ActionResult installed = core.run({ u"store.aur"_s, u"install:aur:ventoy-bin"_s });
        QVERIFY(!installed.failed);
        QCOMPARE(m_done, QStringList { u"install aur:ventoy-bin"_s });
        QVERIFY(installed.message.contains(u"AUR"_s));
        QCOMPARE(installed.undoKind, u"store.remove.id"_s);

        // Nulle part
        const ActionResult nowhere = core.run({ u"store.install"_s, u"zorglub"_s });
        QVERIFY(nowhere.failed);
        QVERIFY(nowhere.message.contains(u"AUR"_s));
    }

    void aSet()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const ActionResult result = core.run({ u"store.install"_s, u"de quoi jouer"_s });
        QVERIFY(!result.failed);
        QCOMPARE(m_done, QStringList { u"set play"_s });
    }

    void removesAndUndoes()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        // Pas installé : rien à retirer
        QVERIFY(core.run({ u"store.remove"_s, u"Firefox"_s }).failed);
        const ActionResult result = core.run({ u"store.remove"_s, u"vlc"_s });
        QVERIFY(!result.failed);
        QCOMPARE(m_done, QStringList { u"remove org.videolan.VLC"_s });
        QCOMPARE(result.undoKind, u"store.install.id"_s);

        // « annule » pendant une installation : elle s'arrête
        m_done.clear();
        m_apps[u"org.mozilla.firefox"_s] = app(u"org.mozilla.firefox"_s, u"Firefox"_s, false, true);
        QVERIFY(!core.run({ u"store.remove.id"_s, u"org.mozilla.firefox"_s }).failed);
        QCOMPARE(m_done, QStringList { u"cancel org.mozilla.firefox"_s });
    }

    void updates()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const ActionResult all = core.run({ u"store.update"_s, {} });
        QVERIFY(!all.failed);
        QVERIFY(all.message.contains(u"2"_s));
        QVERIFY(!core.run({ u"store.update"_s, u"le système"_s }).failed);
        QCOMPARE(m_done, (QStringList { u"update all"_s, u"system"_s }));
    }

    void opens()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        QVERIFY(core.run({ u"store.open"_s, u"updates"_s }).opened);
        QVERIFY(core.run({ u"store.find"_s, u"dessiner"_s }).opened);
        QCOMPARE(m_done, (QStringList { u"show updates  "_s, u"show discover  dessiner"_s }));
    }

    void answersWhileTyping()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const QVariantList rows = core.answers(u"store.install"_s, u"fire"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"title"_s), u"Firefox"_s);
        QCOMPARE(rows.first().toMap().value(u"kind"_s), u"store.install.id"_s);
        // Déjà là : sa fiche
        QCOMPARE(core.answers(u"store.install"_s, u"vlc"_s).first().toMap().value(u"kind"_s), u"store.show.id"_s);
        // Pour retirer : seulement ce qui est installé
        QCOMPARE(core.answers(u"store.remove"_s, u"fire"_s).size(), 0);
        // Le Store dort encore : une rangée qui le dit quand même
        m_up = false;
        QCOMPARE(core.answers(u"store.install"_s, u"fire"_s).size(), 1);
    }
};

QTEST_GUILESS_MAIN(StoreCapabilitiesTest)
#include "tst_storecapabilities.moc"
