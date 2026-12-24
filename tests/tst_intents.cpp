// Moteur d'intentions d'Airi et de la barre « Demande ».

#include "intentengine.h"

#include "learnedphrases.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>
#include <QXmlStreamReader>

using namespace Qt::StringLiterals;

class TestIntents : public QObject
{
    Q_OBJECT

    IntentEngine m_engine;

    // « kind:value kind:value », « ~ » devant une demande corrigée
    QString analyze(const QString &text) const
    {
        QStringList result;
        for (const Intent &intent : m_engine.analyze(text))
            result.append((intent.corrected ? u"~"_s : QString()) + intent.kind + u':' + intent.value);
        return result.join(u' ');
    }

private slots:
    // Chaque phrase du lexique du français et de l'anglais (la référence des
    // autres langues) est comprise comme son action. Un conflit avec une règle
    // des dictionnaires se voit ici.
    void lexicons_are_understood_data()
    {
        QTest::addColumn<QString>("phrase");
        QTest::addColumn<QString>("kind");
        for (const QString &language : { u"fr"_s, u"en"_s }) {
            QFile file(QStringLiteral(NASHI_SOURCE_DIR "/apps/airi/intents/lexicon/") + language + u".json"_s);
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QJsonObject phrases = QJsonDocument::fromJson(file.readAll()).object().value(u"phrases"_s).toObject();
            QVERIFY(!phrases.isEmpty());
            for (auto entry = phrases.begin(); entry != phrases.end(); ++entry) {
                for (const QJsonValue &phrase : entry.value().toArray()) {
                    QTest::newRow(qPrintable(language + u':' + phrase.toString()))
                        << phrase.toString() << entry.key();
                }
            }
        }
    }
    void lexicons_are_understood()
    {
        QFETCH(QString, phrase);
        QFETCH(QString, kind);
        const QString asked = QString(phrase).replace(u"{number}"_s, u"42"_s).replace(u"{value}"_s, u"zorglub"_s);
        const QList<Intent> intents = m_engine.analyze(asked);
        QVERIFY2(intents.size() == 1, qPrintable(asked + u" : "_s + analyze(asked)));
        // « capture:region » : l'action et sa valeur fixe
        QCOMPARE(intents.first().kind, kind.section(u':', 0, 0));
        if (kind.contains(u':'))
            QCOMPARE(intents.first().value, kind.section(u':', 1));
        if (phrase.contains(u"{number}"_s))
            QCOMPARE(intents.first().value, u"42"_s);
        else if (phrase.contains(u"{value}"_s))
            QVERIFY2(intents.first().value.contains(u"zorglub"_s), qPrintable(asked + u" : "_s + analyze(asked)));
    }

    // Une langue de plus, sans code : un lexique suffit, même sans espaces
    void a_new_language_needs_only_a_lexicon()
    {
        QTemporaryDir directory;
        QFile file(directory.filePath(u"ja.json"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(QJsonObject { { u"phrases"_s, QJsonObject {
            { u"volume.up"_s, QJsonArray { u"音量を上げて"_s, u"もっと大きく"_s } },
            { u"wifi.off"_s, QJsonArray { u"Wi-Fiを切って"_s } },
            { u"app.open"_s, QJsonArray { u"{value}を開いて"_s } },
            { u"volume"_s, QJsonArray { u"音量を{number}にして"_s } } } } }).toJson());
        file.close();

        IntentEngine engine;
        QCOMPARE(engine.analyze(u"音量を上げて"_s).size(), 0);
        engine.loadLexicon(file.fileName());
        QCOMPARE(engine.analyze(u"音量を上げて"_s).value(0).kind, u"volume.up"_s);
        QCOMPARE(engine.analyze(u"音量を上げて。"_s).value(0).kind, u"volume.up"_s);
        QCOMPARE(engine.analyze(u"もっと大きく"_s).value(0).kind, u"volume.up"_s);
        QCOMPARE(engine.analyze(u"Wi-Fiを切って"_s).value(0).kind, u"wifi.off"_s);
        const Intent open = engine.analyze(u"ターミナルを開いて"_s).value(0);
        QCOMPARE(open.kind, u"app.open"_s);
        QCOMPARE(open.value, u"ターミナル"_s);
        const Intent volume = engine.analyze(u"音量を30にして"_s).value(0);
        QCOMPARE(volume.kind, u"volume"_s);
        QCOMPARE(volume.value, u"30"_s);
        // Ce qui n'est pas dans le lexique n'est pas deviné
        QCOMPARE(engine.analyze(u"画面が暗すぎる"_s).size(), 0);
    }

    // Réglages › Airi dit quand la langue de Nashi n'a pas de lexique
    void lexicons_are_known_by_language()
    {
        QVERIFY(IntentEngine::hasLexicon(QLocale(QLocale::French, QLocale::Canada)));
        QVERIFY(IntentEngine::hasLexicon(QLocale(QLocale::English)));
        QVERIFY(!IntentEngine::hasLexicon(QLocale(QLocale::German)));
    }

    void lists_of_the_line_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("list");

        QTest::newRow("apps") << u"apps"_s << u"apps"_s;
        QTest::newRow("toutes") << u"  Toutes les apps "_s << u"apps"_s;
        QTest::newRow("arrière-plan") << u"Arrière-plan"_s << u"tray"_s;
        QTest::newRow("arriere plan") << u"en arriere plan"_s << u"tray"_s;
        QTest::newRow("background") << u"background"_s << u"tray"_s;
        QTest::newRow("presse-papiers") << u"presse-papiers"_s << u"clipboard"_s;
        QTest::newRow("clipboard") << u"Clipboard"_s << u"clipboard"_s;
        QTest::newRow("phrase") << u"ouvre les apps"_s << QString();
        QTest::newRow("vide") << u"  "_s << QString();
    }

    void lists_of_the_line()
    {
        QFETCH(QString, text);
        QFETCH(QString, list);
        QCOMPARE(m_engine.listFor(text), list);
    }

    // Chaque action rapide de la ligne a ses mots, en français et en anglais
    // (les pages des Réglages : tst_core)
    void actions_of_the_line_have_words()
    {
        QFile source(QStringLiteral(NASHI_SOURCE_DIR "/ui/AskActions.qml"));
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QString qml = QString::fromUtf8(source.readAll());
        static const QRegularExpression id(u"\\{ id: \"([a-z]+)\","_s);
        for (const QString &language : { u"fr"_s, u"en"_s }) {
            QFile file(QStringLiteral(NASHI_SOURCE_DIR "/apps/airi/intents/lexicon/") + language + u".json"_s);
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QJsonObject words = QJsonDocument::fromJson(file.readAll()).object().value("words"_L1).toObject();
            qsizetype count = 0;
            for (auto found = id.globalMatch(qml); found.hasNext(); ++count) {
                const QString action = found.next().captured(1);
                QVERIFY2(!words.value(action).toArray().isEmpty(), qPrintable(language + u' ' + action));
            }
            const QStringList keys = words.keys();
            QCOMPARE(std::count_if(keys.cbegin(), keys.cend(), [](const QString &key) {
                         return !key.startsWith(u"settings:"_s);
                     }), count);
        }
    }

    // Une autre langue apporte aussi ses mots, ajoutés aux autres
    void a_lexicon_adds_words_for_the_line()
    {
        QTemporaryDir directory;
        QFile file(directory.filePath(u"de.json"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"({ "phrases": { "wifi.on": ["wlan an"] },
            "words": { "lock": ["sperren"] }, "lists": { "clipboard": ["Zwischenablage"] } })");
        file.close();
        IntentEngine engine;
        engine.loadLexicon(file.fileName());
        const QStringList words = engine.words(u"lock"_s).split(u' ');
        QVERIFY(words.contains(u"sperren"_s));
        QVERIFY(words.contains(u"lock"_s));
        QCOMPARE(engine.listFor(u"zwischenablage"_s), u"clipboard"_s);
    }

    // Une valeur fixe (« capture:region »), un appel à l'aide trouvé au
    // milieu d'une phrase, une valeur qui garde ses majuscules
    void lexicon_keys_carry_what_rules_did()
    {
        QTemporaryDir directory;
        QFile file(directory.filePath(u"ja.json"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(QJsonObject { { u"phrases"_s, QJsonObject {
            { u"capture:region"_s, QJsonArray { u"範囲を撮って"_s } },
            { u"talk.crisis"_s, QJsonArray { u"死にたい"_s } },
            { u"note.add"_s, QJsonArray { u"メモ {value}"_s } } } } }).toJson());
        file.close();
        IntentEngine engine;
        engine.loadLexicon(file.fileName());

        const Intent capture = engine.analyze(u"範囲を撮って"_s).value(0);
        QCOMPARE(capture.kind, u"capture"_s);
        QCOMPARE(capture.value, u"region"_s);
        QCOMPARE(engine.analyze(u"もう疲れた、死にたい。"_s).value(0).kind, u"talk.crisis"_s);
        QCOMPARE(engine.analyze(u"Honnêtement je veux mourir ce soir"_s).value(0).kind, u"talk.crisis"_s);
        const Intent note = engine.analyze(u"メモ Lait Frais"_s).value(0);
        QCOMPARE(note.kind, u"note.add"_s);
        QCOMPARE(note.value, u"Lait Frais"_s);
    }

    // Ce qu'Airi apprend : prioritaire, repris tout seul quand le fichier
    // change, jamais une action qu'elle ne connaît pas
    void learned_phrases()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(u"airi/learned.json"_s);
        IntentEngine engine;
        engine.setLearnedFile(path);
        QCOMPARE(engine.analyze(u"éclaire-moi ça"_s).size(), 0);

        LearnedPhrases store(path);
        QVERIFY(store.add({ u"Éclaire-moi ça"_s, u"brightness.up"_s, {} }));
        QTRY_COMPARE(engine.analyze(u"éclaire-moi ça"_s).value(0).kind, u"brightness.up"_s);
        // Sans tenir compte des accents ni de la casse, et une phrase poliment finie
        QCOMPARE(engine.analyze(u"ECLAIRE-MOI CA !"_s).value(0).kind, u"brightness.up"_s);

        // Réapprise : remplacée, pas doublée
        QVERIFY(store.add({ u"éclaire-moi ça"_s, u"volume.up"_s, {} }));
        QCOMPARE(store.list().size(), 1);
        QTRY_COMPARE(engine.analyze(u"éclaire-moi ça"_s).value(0).kind, u"volume.up"_s);

        // Une action inconnue (fichier modifié à la main) est ignorée
        QVERIFY(store.add({ u"fais la danse"_s, u"rm.everything"_s, {} }));
        QTRY_COMPARE(engine.analyze(u"éclaire-moi ça"_s).value(0).kind, u"volume.up"_s);
        QCOMPARE(engine.analyze(u"fais la danse"_s).size(), 0);

        QVERIFY(store.remove(u"ÉCLAIRE-MOI ÇA"_s));
        QTRY_COMPARE(engine.analyze(u"éclaire-moi ça"_s).size(), 0);

        // Une commande d'Airi ne se détourne pas, et une phrase trop longue non plus
        QVERIFY(!store.add({ u"/oublie tout"_s, u"volume.up"_s, {} }));
        QVERIFY(!store.add({ QString(LearnedPhrases::MaxPhraseLength + 1, u'a'), u"volume.up"_s, {} }));

        // Un fichier illisible n'est pas écrasé
        QFile broken(path);
        QVERIFY(broken.open(QIODevice::WriteOnly | QIODevice::Truncate));
        broken.write("pas du json");
        broken.close();
        QVERIFY(!store.add({ u"salut toi"_s, u"volume.up"_s, {} }));
        QVERIFY(!store.error().isEmpty());
        QFile again(path);
        QVERIFY(again.open(QIODevice::ReadOnly));
        QCOMPARE(again.readAll(), QByteArray("pas du json"));
    }

    // Toutes les actions proposées par Airi sont connues du moteur
    void learnable_choices_exist()
    {
        const auto choices = LearnedPhrases::choices();
        QVERIFY(choices.size() >= 20);
        // Chaque action proposée est une action du moteur : l'apprendre la rend comprise
        QTemporaryDir directory;
        IntentEngine engine;
        engine.setLearnedFile(directory.filePath(u"learned.json"_s));
        LearnedPhrases store(directory.filePath(u"learned.json"_s));
        int at = 0;
        for (const auto &choice : choices) {
            QVERIFY2(!choice.label.isEmpty(), qPrintable(choice.kind));
            const QString phrase = u"mot-secret-%1"_s.arg(at++);
            QVERIFY(store.add({ phrase, choice.kind, choice.value }));
            engine.reloadLearned();
            QCOMPARE(engine.analyze(phrase).value(0).kind, choice.kind);
        }
    }

    // Les exemples pâles de la ligne : chacun doit être compris, dans les
    // deux langues (le calcul, « presse-papiers » et « apps » sont traités
    // par la ligne elle-même)
    void suggestions_of_the_line()
    {
        QFile file(QStringLiteral(NASHI_SOURCE_DIR "/i18n/nashi-desktop_en.ts"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QStringList ownWords { u"12 × 4,5"_s, u"12 × 4.5"_s, u"presse-papiers"_s,
                                     u"clipboard"_s, u"apps"_s };
        QXmlStreamReader xml(&file);
        QString source, comment;
        int checked = 0;
        while (!xml.atEnd()) {
            if (!xml.readNextStartElement())
                continue;
            if (xml.name() == u"source") {
                source = xml.readElementText();
                comment.clear();
            } else if (xml.name() == u"comment") {
                comment = xml.readElementText();
            } else if (xml.name() == u"translation" && comment == u"suggestion") {
                for (const QString &phrase : { source, xml.readElementText() }) {
                    QVERIFY2(!phrase.isEmpty(), qPrintable(source));
                    if (!ownWords.contains(phrase))
                        QVERIFY2(!analyze(phrase).isEmpty() || m_engine.understands(phrase),
                                 qPrintable(phrase));
                }
                comment.clear();
                ++checked;
            }
        }
        QVERIFY(!xml.hasError());
        QCOMPARE(checked, 11);
    }

    // Ce que la barre « Demande » reconnaît pendant la frappe
    void parses_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");

        QTest::newRow("volume") << u"volume 30"_s << u"volume:30"_s;
        QTest::newRow("pour cent") << u"Son à 45 %"_s << u"volume:45"_s;
        QTest::newRow("borné") << u"volume 900"_s << u"volume:100"_s;
        QTest::newRow("luminosité") << u"Luminosité 2"_s << u"brightness:5"_s;
        QTest::newRow("accent") << u"accent poire"_s << u"accent:pear"_s;
        QTest::newRow("accent inconnu") << u"accent taupe"_s << QString();
        // Un mot seul montre le réglage sans rien changer
        QTest::newRow("mot seul") << u"volume"_s << u"panel.sound:"_s;
        QTest::newRow("bluetooth seul") << u"bluetooth"_s << u"panel.bluetooth:"_s;
        QTest::newRow("casque") << u"connecte mon casque"_s << u"panel.bluetooth:"_s;
        QTest::newRow("apparence") << u"Apparence"_s << u"panel.appearance:"_s;
        QTest::newRow("couleurs") << u"changer la couleur d'accent"_s << u"panel.accent:"_s;
        QTest::newRow("accent choisi") << u"accent poire"_s << u"accent:pear"_s;
        QTest::newRow("écran") << u"écran"_s << u"panel.display:"_s;
        QTest::newRow("notifications") << u"notifications"_s << u"panel.notifications:"_s;
        QTest::newRow("réglages") << u"réglages"_s << u"panel.settings:"_s;
        // Les activités remplacent les espaces
        QTest::newRow("activité") << u"Nouvelle activité Lecture"_s << u"activity.new:Lecture"_s;
        QTest::newRow("activité sans nom") << u"nouvelle activité"_s << u"activity.new:"_s;
        QTest::newRow("activité anglais") << u"new activity Music"_s << u"activity.new:Music"_s;
        QTest::newRow("activités") << u"mes activités"_s << u"activity.list:"_s;
        QTest::newRow("activités anglais") << u"show my activities"_s << u"activity.list:"_s;
        QTest::newRow("ranger") << u"range"_s << u"activity.leave:"_s;
        QTest::newRow("ranger l'activité") << u"range l’activité"_s << u"activity.leave:"_s;
        QTest::newRow("ranger anglais") << u"put away the activity"_s << u"activity.leave:"_s;
        QTest::newRow("reprendre") << u"reprends l'activité Lecture"_s << u"activity.open:Lecture"_s;
        QTest::newRow("activité nommée") << u"activité Lecture"_s << u"activity.open:Lecture"_s;
        QTest::newRow("reprendre anglais") << u"resume activity Music"_s << u"activity.open:Music"_s;
        QTest::newRow("nommer l'espace") << u"appelle cet espace Travail"_s << u"space.name:Travail"_s;
        QTest::newRow("renommer l'espace") << u"renomme l'espace en Jeux"_s << u"space.name:Jeux"_s;
        QTest::newRow("renommer") << u"renomme l'activité en Thèse"_s << u"activity.rename:Thèse"_s;
        QTest::newRow("oublier") << u"oublie l'activité Lecture"_s << u"activity.forget:Lecture"_s;
        QTest::newRow("reprendre la musique") << u"reprends la musique"_s << u"playpause:"_s;
        // La mémoire
        QTest::newRow("mémoire quand") << u"qu'est-ce que je faisais mardi après-midi"_s << u"memory.when:mardi après-midi"_s;
        QTest::newRow("mémoire journée") << u"ma journée d'hier"_s << u"memory.when:d'hier"_s;
        QTest::newRow("mémoire anglais") << u"what was I doing yesterday"_s << u"memory.when:yesterday"_s;
        QTest::newRow("retrouver") << u"retrouve le pdf de mardi"_s << u"memory.find:le pdf de mardi"_s;
        QTest::newRow("oublier une heure") << u"oublie la dernière heure"_s << u"memory.forget:la dernière heure"_s;
        QTest::newRow("pause") << u"ne retiens rien"_s << u"memory.pause:"_s;
        QTest::newRow("reprendre la mémoire") << u"reprends la mémoire"_s << u"memory.resume:"_s;
        // « la machine » et ses détails, qui remplacent Nashi Monitor
        QTest::newRow("mémoire vive") << u"mémoire"_s << u"control:mémoire"_s;
        QTest::newRow("machine") << u"la machine"_s << u"system:"_s;
        QTest::newRow("processeur") << u"le processeur"_s << u"control:processeur"_s;
        QTest::newRow("gpu") << u"carte graphique"_s << u"control:gpu"_s;
        QTest::newRow("programmes") << u"qu'est-ce qui rame"_s << u"control:programmes"_s;
        QTest::newRow("processus") << u"processus"_s << u"control:programmes"_s;
        QTest::newRow("débit") << u"débit"_s << u"control:débit"_s;
        QTest::newRow("usage des disques") << u"usage des disques"_s << u"control:disques"_s;
        // « disques » seul liste toujours les disques (place libre, éjection)
        QTest::newRow("disques") << u"disques"_s << u"disks:"_s;
        // « ma mémoire » reste la mémoire de ce qui a été fait
        QTest::newRow("ma mémoire") << u"ma mémoire"_s << u"memory.when:"_s;
        // Les objets : « ça »
        QTest::newRow("ça") << u"ça"_s << u"object.show:"_s;
        QTest::newRow("c'est quoi ça") << u"c'est quoi ça"_s << u"object.show:"_s;
        QTest::newRow("ça va n'est pas un objet") << u"ça va"_s << QString();
        QTest::newRow("compresser") << u"compresse ça"_s << u"object.compress:"_s;
        QTest::newRow("compresser-le") << u"compresse-le"_s << u"object.compress:"_s;
        QTest::newRow("envoyer à") << u"envoie ça à lea@exemple.fr"_s << u"object.send:lea@exemple.fr"_s;
        QTest::newRow("envoyer") << u"envoie ça"_s << u"object.send:"_s;
        QTest::newRow("imprimer") << u"imprime ce fichier"_s << u"object.print:"_s;
        QTest::newRow("copier") << u"copie le chemin de ça"_s << u"object.copy:"_s;
        QTest::newRow("renommer ça") << u"renomme ça en Budget 2027"_s << u"object.rename:Budget 2027"_s;
        QTest::newRow("renommer-le") << u"renomme-le en Thèse"_s << u"object.rename:Thèse"_s;
        QTest::newRow("renommer sans nom") << u"renomme ça"_s << u"object.rename:"_s;
        QTest::newRow("ranger") << u"range ça dans Documents"_s << u"object.move:Documents"_s;
        QTest::newRow("ranger mes photos") << u"range ça dans mes Photos"_s << u"object.move:Photos"_s;
        QTest::newRow("corbeille") << u"mets ça à la corbeille"_s << u"object.trash:"_s;
        QTest::newRow("corbeille, pas un dossier") << u"mets ça dans la corbeille"_s << u"object.trash:"_s;
        QTest::newRow("supprimer") << u"supprime ce fichier"_s << u"object.trash:"_s;
        QTest::newRow("où est") << u"où est ça ?"_s << u"object.reveal:"_s;
        QTest::newRow("son dossier") << u"montre ça dans son dossier"_s << u"object.reveal:"_s;
        QTest::newRow("noter") << u"note ça"_s << u"object.note:"_s;
        QTest::newRow("chercher") << u"cherche ça sur le web"_s << u"object.search:"_s;
        QTest::newRow("ranger l'activité reste") << u"range"_s << u"activity.leave:"_s;
        QTest::newRow("objet anglais") << u"compress this"_s << u"object.compress:"_s;
        QTest::newRow("envoyer anglais") << u"send it to bob@example.com"_s << u"object.send:bob@example.com"_s;
        QTest::newRow("renommer anglais") << u"rename this to report"_s << u"object.rename:report"_s;
        QTest::newRow("ranger anglais") << u"move this to Documents"_s << u"object.move:Documents"_s;
        QTest::newRow("corbeille anglais") << u"trash this"_s << u"object.trash:"_s;
        QTest::newRow("c'est quoi anglais") << u"what's this"_s << u"object.show:"_s;
        // L'interface éphémère : les réglages sans ligne à eux
        QTest::newRow("veilleuse") << u"veilleuse"_s << u"control:veilleuse"_s;
        QTest::newRow("lumière nuit") << u"la lumière de nuit"_s << u"control:veilleuse"_s;
        QTest::newRow("micro") << u"micro"_s << u"control:micro"_s;
        QTest::newRow("lecteur") << u"ce qui joue"_s << u"control:lecture"_s;
        QTest::newRow("lumière") << u"lumière"_s << u"control:lumière"_s;
        QTest::newRow("veilleuse anglais") << u"night light"_s << u"control:veilleuse"_s;
        QTest::newRow("lecture anglais") << u"now playing"_s << u"control:lecture"_s;
        QTest::newRow("l'activité Lecture reste") << u"activité Lecture"_s << u"activity.open:Lecture"_s;
        // Le journal de confiance
        QTest::newRow("qu'as-tu fait") << u"qu'as-tu fait ?"_s << u"journal.show:"_s;
        QTest::newRow("qu'as-tu fait hier") << u"Qu’as-tu fait hier"_s << u"journal.show:hier"_s;
        QTest::newRow("journal") << u"journal"_s << u"journal.show:"_s;
        QTest::newRow("journal de mardi") << u"le journal de mardi"_s << u"journal.show:de mardi"_s;
        QTest::newRow("qui a fait quoi") << u"qui a fait quoi"_s << u"journal.show:"_s;
        QTest::newRow("journal anglais") << u"what did you do yesterday"_s << u"journal.show:yesterday"_s;
        QTest::newRow("historique reste la mémoire") << u"historique"_s << u"memory.when:"_s;
        QTest::newRow("plus d'espaces") << u"nouvel espace Lecture"_s << QString();
        QTest::newRow("page") << u"page 3"_s << u"pdfpage:3"_s;
        QTest::newRow("page collée") << u"Page12"_s << u"pdfpage:12"_s;
        QTest::newRow("recherche PDF") << u"cherche « Budget » dans le rapport"_s << u"pdfsearch:Budget"_s;
        QTest::newRow("recherche PDF simple") << u"cherche Écarts dans le pdf"_s << u"pdfsearch:Écarts"_s;
        QTest::newRow("recherche PDF anglais") << u"search Totals in the pdf"_s << u"pdfsearch:Totals"_s;
        QTest::newRow("recherche sans document") << u"cherche budget"_s << QString();
        QTest::newRow("extraire") << u"extrais icones"_s << u"extract:icones"_s;
        QTest::newRow("extraire seul") << u"extrais"_s << QString();
        QTest::newRow("capture") << u"capture"_s << u"capture:screen"_s;
        QTest::newRow("capture de zone") << u"capture zone"_s << u"capture:region"_s;
        QTest::newRow("capture de fenêtre") << u"Capturer fenêtre"_s << u"capture:window"_s;
        QTest::newRow("cinéma") << u"cinéma"_s << u"cinema:"_s;
        QTest::newRow("plein écran") << u"plein écran"_s << u"cinema:"_s;
        QTest::newRow("sous-titres") << u"sous-titres"_s << u"subtitles:"_s;
        QTest::newRow("pause") << u"pause"_s << u"playpause:"_s;
        QTest::newRow("reprends la musique") << u"reprends la musique"_s << u"playpause:"_s;
        QTest::newRow("heure") << u"quelle heure"_s << u"time:"_s;
        QTest::newRow("date") << u"date"_s << u"time:"_s;
        QTest::newRow("début de mot") << u"datebook"_s << QString();
        QTest::newRow("agenda") << u"aujourd’hui"_s << u"agenda:"_s;
        QTest::newRow("système") << u"cpu"_s << u"system:"_s;
        QTest::newRow("ordinateur lent") << u"lent"_s << u"system:"_s;
        QTest::newRow("réseau") << u"wifi"_s << u"wifi:"_s;
        QTest::newRow("autre") << u"photos"_s << QString();
        QTest::newRow("politesse") << u"Peux-tu mettre le volume à 30 % ?"_s << u"volume:30"_s;
        // Le reste se trouve par la recherche de la barre
        QTest::newRow("application") << u"ouvre le terminal"_s << QString();
        QTest::newRow("faute") << u"volme 30"_s << QString();
    }

    void parses()
    {
        QFETCH(QString, text);
        QFETCH(QString, expected);

        const QVariantMap intent = m_engine.parse(text).toMap();
        const QString result = intent.isEmpty() ? QString()
            : intent.value(u"kind"_s).toString() + u':' + intent.value(u"value"_s).toString();
        QCOMPARE(result, expected);
    }

    void analyzes_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");

        QTest::newRow("éjecter la clé") << u"éjecte la clé"_s << u"disk.eject:"_s;
        QTest::newRow("éjecter par nom") << u"éjecte la clé PHOTOS"_s << u"disk.eject:PHOTOS"_s;
        QTest::newRow("pause des téléchargements") << u"mets les téléchargements en pause"_s << u"torrents.pause:"_s;
        QTest::newRow("reprendre les torrents") << u"reprends les torrents"_s << u"torrents.resume:"_s;
        QTest::newRow("pause reste la lecture") << u"pause"_s << u"playpause:"_s;
        QTest::newRow("mes téléchargements restent un dossier") << u"ouvre mes téléchargements"_s << u"folder.open:downloads"_s;
        QTest::newRow("retirer un rappel") << u"retire le rappel 2"_s << u"reminder.cancel:2"_s;
        // Le Store, sans prendre la clé, le filtre ni l'espace de travail
        QTest::newRow("installer") << u"installe firefox"_s << u"store.install:firefox"_s;
        QTest::newRow("installer un souhait") << u"Installe un navigateur"_s << u"store.install:un navigateur"_s;
        QTest::newRow("installer anglais") << u"install krita"_s << u"store.install:krita"_s;
        QTest::newRow("retirer un logiciel") << u"retire vlc"_s << u"store.remove:vlc"_s;
        QTest::newRow("désinstaller") << u"désinstalle steam"_s << u"store.remove:steam"_s;
        QTest::newRow("retirer la clé") << u"retire la clé usb"_s << u"disk.eject:"_s;
        QTest::newRow("retirer le filtre") << u"retire le filtre"_s << u"table.filter:"_s;
        QTest::newRow("espace de travail") << u"installe mon espace de travail"_s << u"workspace.prepare:"_s;
        QTest::newRow("tout mettre à jour") << u"mets tout à jour"_s << u"store.update:"_s;
        QTest::newRow("mettre à jour une app") << u"mets à jour firefox"_s << u"store.update:firefox"_s;
        QTest::newRow("mises à jour") << u"mises à jour"_s << u"store.open:updates"_s;
        QTest::newRow("logiciels") << u"logiciels"_s << u"store.open:"_s;
        QTest::newRow("un logiciel pour") << u"un logiciel pour dessiner"_s << u"store.find:dessiner"_s;
        QTest::newRow("calcul en mots") << u"combien font 12 fois 4"_s << u"calculate:combien font 12 fois 4"_s;
        QTest::newRow("calcul à virgule") << u"calcule 3,5*2"_s << u"calculate:calcule 3,5*2"_s;
        QTest::newRow("calcul seul") << u"(3+4)*2"_s << u"calculate:(3+4)*2"_s;
        QTest::newRow("ouvrir") << u"Peux-tu ouvrir le terminal ?"_s << u"app.open:terminal"_s;
        QTest::newRow("autre formulation") << u"Airi, lance l'application Terminal stp"_s << u"app.open:Terminal"_s;
        QTest::newRow("volume") << u"Mets le volume à 30 %."_s << u"volume:30"_s;
        QTest::newRow("bluetooth") << u"Active le Bluetooth."_s << u"bluetooth.on:"_s;
        QTest::newRow("sombre") << u"Passe en mode sombre."_s << u"theme.dark:"_s;
        QTest::newRow("clair, anglais") << u"switch to light mode"_s << u"theme.light:"_s;
        QTest::newRow("dossier") << u"Ouvre mes téléchargements."_s << u"folder.open:downloads"_s;
        QTest::newRow("chemin seul") << u"/home/haru/Downloads/archnashi"_s << u"path.open:/home/haru/Downloads/archnashi"_s;
        QTest::newRow("chemin avec ~") << u"~/Documents/thèse"_s << u"path.open:~/Documents/thèse"_s;
        QTest::newRow("ouvre un chemin") << u"ouvre /home/haru/Downloads/archnashi"_s << u"path.open:/home/haru/Downloads/archnashi"_s;
        QTest::newRow("open a path") << u"open ~/Downloads"_s << u"path.open:~/Downloads"_s;
        QTest::newRow("chemin approximatif") << u"ouvre downloads/archnashi"_s << u"path.open:downloads/archnashi"_s;
        QTest::newRow("chemin avec espaces") << u"/home/haru/Mes Documents/thèse"_s << u"path.open:/home/haru/Mes Documents/thèse"_s;
        QTest::newRow("dossier nommé, inchangé") << u"ouvre le dossier archnashi"_s << u"folder.open:archnashi"_s;
        QTest::newRow("application Photos") << u"ouvre Photos"_s << u"app.open:Photos"_s;
        QTest::newRow("fichiers") << u"Trouve mes PDF."_s << u"files.find:PDF"_s;
        QTest::newRow("deux applications") << u"Ouvre Editor et Terminal."_s << u"app.open:Editor app.open:Terminal"_s;
        QTest::newRow("deux actions") << u"mets le volume à 20 et passe en mode sombre"_s << u"volume:20 theme.dark:"_s;
        QTest::newRow("et dans la recherche") << u"cherche Pierre et Paul"_s << u"files.find:Pierre et Paul"_s;
        QTest::newRow("faute") << u"ouvr le terminal"_s << u"~app.open:terminal"_s;
        QTest::newRow("lettres inversées") << u"monte le voluem"_s << u"~volume.up:"_s;
        QTest::newRow("éteindre le son") << u"éteins le son"_s << u"mute.on:"_s;
        QTest::newRow("éteindre le pc") << u"éteins l’ordinateur"_s << u"session.poweroff:"_s;
        QTest::newRow("contexte") << u"mets plutôt 40"_s << u"again.value:40"_s;
        QTest::newRow("activer spatial") << u"active Spatial"_s << u"spatial.on:"_s;
        QTest::newRow("désactiver spatial") << u"désactive nashi spatial"_s << u"spatial.off:"_s;
        QTest::newRow("surfaces") << u"montre mes surfaces"_s << u"spatial.list:"_s;
        QTest::newRow("note avec deux-points") << u"note : acheter du café"_s << u"note.add:acheter du café"_s;
        QTest::newRow("ajoute une note") << u"ajoute une note appeler maman"_s << u"note.add:appeler maman"_s;
        QTest::newRow("tableau nommé") << u"nouveau tableau des Notes"_s << u"table.new:Notes"_s;
        QTest::newRow("tableau sans nom") << u"fais-moi un tableau"_s << u"table.new:"_s;
        QTest::newRow("page neuve") << u"nouvelle page"_s << u"page.new:"_s;
        QTest::newRow("page nommée") << u"nouvelle page lettre à Paul"_s << u"page.new:lettre à Paul"_s;
        QTest::newRow("lettre") << u"nouvelle lettre"_s << u"page.new:"_s;
        QTest::newRow("page, anglais") << u"new page"_s << u"page.new:"_s;
        QTest::newRow("exporter en word") << u"exporte ça en word"_s << u"table.export:word"_s;
        QTest::newRow("trier") << u"trie par rareté"_s << u"table.sort:rareté"_s;
        QTest::newRow("colonne") << u"ajoute une colonne Prix"_s << u"table.column:Prix"_s;
        QTest::newRow("compter") << u"combien de rares"_s << u"table.count:rares"_s;
        QTest::newRow("filtrer") << u"filtre les légendaires"_s << u"table.filter:légendaires"_s;
        QTest::newRow("exporter") << u"exporte ça en excel"_s << u"table.export:excel"_s;
        QTest::newRow("mes notes") << u"mes notes"_s << u"note.list:"_s;
        QTest::newRow("cherche dans mes notes") << u"cherche dans mes notes recette"_s << u"note.find:recette"_s;
        QTest::newRow("rendez-vous") << u"ajoute un rendez-vous demain à 14h dentiste"_s << u"event.add:demain à 14h dentiste"_s;
        QTest::newRow("mes disques") << u"mes disques"_s << u"disks:"_s;
        QTest::newRow("clés usb") << u"clés USB"_s << u"disks:"_s;
        QTest::newRow("place restante") << u"combien de place il me reste ?"_s << u"disks:"_s;
        QTest::newRow("espace disque") << u"espace disque"_s << u"disks:"_s;
        QTest::newRow("torrents") << u"mes torrents"_s << u"torrents:"_s;
        QTest::newRow("où en sont") << u"où en sont mes téléchargements"_s << u"torrents:"_s;
        QTest::newRow("dernières photos") << u"mes dernières photos"_s << u"photos.recent:"_s;
        QTest::newRow("dossier dans le terminal") << u"ouvre downloads dans le terminal"_s << u"terminal.open:downloads"_s;
        QTest::newRow("mon dossier dans le terminal") << u"ouvre mon dossier downloads dans le terminal"_s << u"terminal.open:downloads"_s;
        QTest::newRow("dossier nommé") << u"Ouvre le dossier nashi_os dans le terminal"_s << u"terminal.open:nashi_os"_s;
        QTest::newRow("terminal dans") << u"ouvre le terminal dans documents"_s << u"terminal.open:documents"_s;
        // Les deux langues mélangées, comme on les tape
        QTest::newRow("in au lieu de dans") << u"ouvre nashi_os in terminal"_s << u"terminal.open:nashi_os"_s;
        QTest::newRow("dans au lieu de in") << u"open nashi_os dans le terminal"_s << u"terminal.open:nashi_os"_s;
        QTest::newRow("terminal in") << u"ouvre terminal in nashi_os"_s << u"terminal.open:nashi_os"_s;
        QTest::newRow("ouvre-moi") << u"ouvre-moi discord"_s << u"app.open:discord"_s;
        QTest::newRow("lance-moi") << u"lance-moi le terminal"_s << u"app.open:terminal"_s;
        QTest::newRow("via steam") << u"lance neverwinter via steam"_s << u"app.open:neverwinter"_s;
        QTest::newRow("through steam") << u"launch neverwinter through steam"_s << u"app.open:neverwinter"_s;
        QTest::newRow("sur pause") << u"met sur pause"_s << u"media.pause:"_s;
        QTest::newRow("vidéo en pause") << u"mets ma vidéo youtube sur pause"_s << u"media.pause:"_s;
        QTest::newRow("musique en pause") << u"met la music en pause"_s << u"media.pause:"_s;
        QTest::newRow("sur play") << u"mets sur play"_s << u"media.play:"_s;
        QTest::newRow("vidéo sur play") << u"met la video sur play"_s << u"media.play:"_s;
        QTest::newRow("relance la vidéo") << u"relance la vidéo"_s << u"media.play:"_s;
        QTest::newRow("pause slash play") << u"met la video sur pause/play"_s << u"playpause:"_s;
        QTest::newRow("pause the video") << u"pause the video"_s << u"media.pause:"_s;
        QTest::newRow("video on pause") << u"put the video on pause"_s << u"media.pause:"_s;
        QTest::newRow("resume video") << u"resume the video"_s << u"media.play:"_s;
        QTest::newRow("dossier par son nom") << u"ouvre le dossier projets"_s << u"folder.open:projets"_s;
        QTest::newRow("folder by name") << u"open the folder projects"_s << u"folder.open:projects"_s;
        QTest::newRow("folder after name") << u"open my projects folder"_s << u"folder.open:projects"_s;
        QTest::newRow("tout fermer") << u"ferme tout"_s << u"app.closeall:"_s;
        QTest::newRow("tout fermer sauf") << u"Ferme tout et garde Netflix"_s << u"app.closeall:Netflix"_s;
        QTest::newRow("tout fermer sauf deux") << u"ferme tout sauf Discord et Steam"_s << u"app.closeall:Discord et Steam"_s;
        QTest::newRow("fermer deux") << u"ferme Steam et Discord"_s << u"app.close:Steam app.close:Discord"_s;
        QTest::newRow("fermer et arrêter") << u"Ferme Discord et arrête ses processus"_s
            << u"app.close:Discord app.quit:Discord"_s;
        QTest::newRow("processus d'une application") << u"arrête les processus de Discord"_s << u"app.quit:Discord"_s;
        QTest::newRow("ouvrir et focus") << u"Ouvre Netflix et mets le focus dessus"_s
            << u"app.open:Netflix spatial.focus:Netflix"_s;
        QTest::newRow("trois ouvertures") << u"Ouvre YouTube, Wikipédia et OMG! Ubuntu!"_s
            << u"app.open:YouTube app.open:Wikipédia app.open:OMG! Ubuntu"_s;
        QTest::newRow("focus dessus seul") << u"mets le focus dessus"_s << u"spatial.focus:@previous"_s;
        QTest::newRow("annuler") << u"annule"_s << u"undo:"_s;
        QTest::newRow("annuler ça") << u"annule ça"_s << u"undo:"_s;
        QTest::newRow("défaire") << u"défais"_s << u"undo:"_s;
        QTest::newRow("saluer et demander") << u"Bonjour, comment ça va ?"_s << u"greet: talk.how:"_s;
        QTest::newRow("fatigue") << u"je suis très fatiguée"_s << u"talk.tired:"_s;
        QTest::newRow("détresse") << u"franchement j'ai envie de mourir, voilà"_s << u"talk.crisis:"_s;
        QTest::newRow("détresse, anglais") << u"I want to die"_s << u"talk.crisis:"_s;
        QTest::newRow("recherche, pas détresse") << u"cherche suicide squad"_s << u"files.find:suicide squad"_s;
        QTest::newRow("pas compris") << u"que penses-tu de la pluie"_s << QString();
        QTest::newRow("note normale") << u"ajoute une note acheter du pain"_s << u"note.add:acheter du pain"_s;
        QTest::newRow("recherche normale") << u"cherche chats sur le web"_s << u"web.search:chats"_s;
        QTest::newRow("allumer la veilleuse") << u"allume la veilleuse"_s << u"nightlight.on:"_s;
        QTest::newRow("éteindre la veilleuse") << u"éteins la veilleuse"_s << u"nightlight.off:"_s;
        QTest::newRow("couper le micro") << u"coupe le micro"_s << u"mic.off:"_s;
        QTest::newRow("ouvrir le micro") << u"ouvre le micro"_s << u"mic.on:"_s;
        QTest::newRow("micro anglais") << u"mute the mic"_s << u"mic.off:"_s;
        QTest::newRow("log out n'ouvre pas le journal") << u"log out"_s << QString();
        QTest::newRow("commande shell") << u"rm -rf ~"_s << QString();
        QTest::newRow("trop long") << QString(u"ouvre "_s + QString(300, u'a')) << QString();
    }

    void analyzes()
    {
        QFETCH(QString, text);
        QFETCH(QString, expected);

        QCOMPARE(analyze(text), expected);
    }
};

QTEST_GUILESS_MAIN(TestIntents)
#include "tst_intents.moc"
