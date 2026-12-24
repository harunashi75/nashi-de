#include "storecapabilities.h"

#include <QSignalSpy>
#include <QTest>
#include <QTimer>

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
    QString m_update = u"started"_s;
    // Le Store prend son temps : chaque réponse attend un tour de boucle
    bool m_slow = false;

    template<typename T>
    void answer(const StoreCapabilities::Then<T> &then, const T &value)
    {
        if (m_slow)
            QTimer::singleShot(5, this, [then, value] { then(value); });
        else
            then(value);
    }

    StoreCapabilities::Sources sources()
    {
        return {
            .find = [this](const QString &query, int limit, const auto &then) {
                if (!m_up)
                    return answer<std::optional<QVariantList>>(then, std::nullopt);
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
                answer<std::optional<QVariantList>>(then, rows.mid(0, limit));
            },
            .findAur = [this](const QString &query, int limit, const auto &then) {
                if (!m_up)
                    return answer<std::optional<QVariantList>>(then, std::nullopt);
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
                answer<std::optional<QVariantList>>(then, rows.mid(0, limit));
            },
            .details = [this](const QString &id, const auto &then) {
                for (const QVariantMap &a : std::as_const(m_aur)) {
                    if (a.value(u"id"_s) == id)
                        return answer<QVariantMap>(then, a);
                }
                answer<QVariantMap>(then, m_apps.value(id));
            },
            .install = [this](const QString &id, const auto &then) { m_done << u"install "_s + id; answer<bool>(then, true); },
            .remove = [this](const QString &id, const auto &then) { m_done << u"remove "_s + id; answer<bool>(then, true); },
            .update = [this](const QString &id, const auto &then) { m_done << u"update "_s + id; answer<bool>(then, true); },
            .cancel = [this](const QString &id) { m_done << u"cancel "_s + id; },
            .updateAll = [this](const auto &then) {
                if (!m_up)
                    return answer<std::optional<int>>(then, std::nullopt);
                m_done << u"update all"_s;
                answer<std::optional<int>>(then, 2);
            },
            .sets = [this](const auto &then) {
                if (!m_up)
                    return answer<std::optional<QVariantList>>(then, std::nullopt);
                answer<std::optional<QVariantList>>(then, QVariantList { QVariantMap {
                    { u"id"_s, u"play"_s }, { u"name"_s, u"Jouer"_s }, { u"missing"_s, 2 } } });
            },
            .installSet = [this](const QString &set, const auto &then) { m_done << u"set "_s + set; answer<int>(then, 2); },
            .systemUpdates = [this](const auto &then) { answer<int>(then, 34); },
            .updateSystem = [this](bool everything, const auto &then) {
                m_done << (everything ? u"everything"_s : u"system"_s);
                answer<QString>(then, m_up ? m_update : QString());
            },
            .show = [this](const QString &page, const QString &id, const QString &query) {
                m_done << u"show "_s + page + u' ' + id + u' ' + query;
            },
        };
    }

private slots:
    void init()
    {
        m_up = true;
        m_slow = false;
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

    // Un éditeur pas vérifié par Flathub : la ligne le dit, et pas pour les autres
    void saysUnverified()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        const ActionResult plain = core.run({ u"store.install"_s, u"Brave"_s });
        QVERIFY(!plain.failed);
        QVERIFY(!plain.message.contains(u"vérifié"_s));
        m_apps[u"org.mozilla.firefox"_s].insert(u"unverified"_s, true);
        const ActionResult warned = core.run({ u"store.install"_s, u"Firefox"_s });
        QVERIFY(!warned.failed);
        QVERIFY(warned.message.contains(u"pas vérifié"_s));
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
        const ActionResult apps = core.run({ u"store.update"_s, u"mes logiciels"_s });
        QVERIFY(!apps.failed);
        QVERIFY(apps.message.contains(u"2"_s));
        QVERIFY(!core.run({ u"store.update"_s, u"le système"_s }).failed);
        // « mets tout à jour » : le système aussi, et le Store montre où il en est
        const ActionResult all = core.run({ u"store.update"_s, {} });
        QVERIFY(!all.failed);
        QVERIFY(all.opened);
        QCOMPARE(m_done, (QStringList { u"update all"_s, u"system"_s, u"show updates  "_s, u"everything"_s, u"show updates  "_s }));

        m_done.clear();
        m_update = u"nothing"_s;
        QVERIFY(!core.run({ u"store.update"_s, {} }).failed);
        m_update = u"busy"_s;
        QVERIFY(core.run({ u"store.update"_s, {} }).failed);
        QCOMPARE(m_done, (QStringList { u"everything"_s, u"everything"_s }));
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

    // Le Store est lent : la demande rend la main tout de suite, et chaque
    // étape arrive ensuite, jusqu'à « annule »
    void neverWaits()
    {
        NashiCore core(nullptr);
        StoreCapabilities store(sources());
        store.registerIn(core);
        m_slow = true;
        QSignalSpy waiting(&core, &NashiCore::waiting);
        QSignalSpy responded(&core, &NashiCore::responded);

        const ActionResult first = core.run({ u"store.install"_s, u"Firefox"_s });
        QVERIFY(first.later);
        QVERIFY(!first.failed);
        QVERIFY(m_done.isEmpty());
        QVERIFY(core.working());
        QCOMPARE(waiting.size(), 1);
        QVERIFY(waiting.first().at(1).toString().contains(u"Firefox"_s));
        QCOMPARE(responded.size(), 0);

        QTRY_COMPARE(responded.size(), 1);
        QVERIFY(responded.first().at(1).toBool());
        QCOMPARE(m_done, QStringList { u"install org.mozilla.firefox"_s });
        QVERIFY(!core.working());

        // Le choix arrive aussi, entier, à qui l'attend (Airi)
        ActionResult asked;
        core.executeLater({ u"store.install"_s, u"un navigateur"_s }, false,
                          [&asked](const ActionResult &result) { asked = result; });
        QVERIFY(asked.choices.isEmpty());
        QTRY_COMPARE(asked.choices.size(), 3);
        QVERIFY(!asked.later);

        // « annule » défait l'installation de Firefox, sans attendre non plus
        m_done.clear();
        m_apps[u"org.mozilla.firefox"_s] = app(u"org.mozilla.firefox"_s, u"Firefox"_s, true);
        ActionResult undone;
        core.executeLater({ u"undo"_s, {} }, false, [&undone](const ActionResult &result) { undone = result; });
        QVERIFY(m_done.isEmpty());
        QTRY_VERIFY(!undone.message.isEmpty());
        QVERIFY(undone.message.contains(u"annulé"_s));
        QCOMPARE(m_done, QStringList { u"remove org.mozilla.firefox"_s });
        QVERIFY(core.lastUndoable().isEmpty());
    }
};

QTEST_GUILESS_MAIN(StoreCapabilitiesTest)
#include "tst_storecapabilities.moc"
