#include "airiservice.h"
#include "assistant.h"
#include "learnedphrases.h"
#include "reminders.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Note les demandes au lieu d'agir
class FakeActions : public Actions
{
public:
    QStringList done;

    ActionResult run(const Intent &intent) override
    {
        done.append(intent.kind + u':' + intent.value);
        if (intent.kind == "app.open"_L1 && intent.value == "office"_L1)
            return { u"Laquelle ?"_s, { { u"writer"_s, u"Writer"_s }, { u"calc"_s, u"Calc"_s } } };
        return { u"fait"_s };
    }
};

class TestAiri : public QObject
{
    Q_OBJECT

    static void write(const QString &path, const QByteArray &data)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(data);
    }

    static QByteArray read(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    // Disposition d'une ancienne installation d'Airi Mini
    static void oldInstall(const QString &root)
    {
        write(root + u"/data/memory.json"_s, R"({"long_term": ["Aime le thé"]})");
        write(root + u"/data/identity.json"_s, R"({"name": "A.I.R.I.", "extra": 1})");
        write(root + u"/config/personality.json"_s, R"({"tone": ["douce"]})");
        write(root + u"/data/sessions/f5376384-d8d6-44a5-8d48-dcf467af23d6.json"_s,
            R"({"id": "f5376384-d8d6-44a5-8d48-dcf467af23d6", "title": "Éléphant",
                "messages": [{"role": "user", "content": "salut", "kind": "chat", "interrupted": false},
                             {"role": "assistant", "content": "coucou", "kind": "chat", "interrupted": false}],
                "activity": "", "mood": "", "summary": "gardé", "summary_upto": 2,
                "updated_at": "2026-11-01T10:00:00+00:00"})");
    }

private slots:
    void conversationAndMemory()
    {
        QTemporaryDir dir;
        Assistant airi(dir.path());

        const QString id = airi.send({}, u"Bonjour toi"_s);
        QVERIFY(!id.isEmpty());
        QCOMPARE(airi.messages(id).size(), 2);
        QCOMPARE(airi.sessions().first().toMap().value(u"title"_s).toString(), u"Bonjour toi"_s);

        QCOMPARE(airi.send(id, u"/retiens Aime le thé"_s), id);
        QCOMPARE(airi.send(id, u"retiens ceci : Code en C++"_s), id);
        QCOMPARE(airi.facts(), QStringList({ u"Aime le thé"_s, u"Code en C++"_s }));
        QCOMPARE(airi.send(id, u"/oublie 1"_s), id);
        QCOMPARE(airi.facts(), QStringList { u"Code en C++"_s });

        // Refusée : rien n'est enregistré
        const auto before = airi.messages(id).size();
        QVERIFY(airi.send(id, u"/oublie 9"_s).isEmpty());
        QVERIFY(!airi.error().isEmpty());
        QVERIFY(airi.send(id, u"/familiarite nan"_s).isEmpty());
        QVERIFY(airi.send(id, u"/inconnue"_s).isEmpty());
        QCOMPARE(airi.messages(id).size(), before);

        QCOMPARE(airi.sessions(u"BONJOUR"_s).size(), 1);
        // Sous le titre : ce qui contient la recherche
        QVERIFY(airi.sessions(u"BONJOUR"_s).first().toMap().value(u"excerpt"_s).toString()
                    .contains(u"bonjour"_s, Qt::CaseInsensitive));
        QVERIFY(!airi.sessions().first().toMap().value(u"excerpt"_s).toString().isEmpty());
        QCOMPARE(airi.sessions(u"absent"_s).size(), 0);
        QVERIFY(airi.rename(id, u"  Mon   titre "_s));
        QCOMPARE(airi.sessions().first().toMap().value(u"title"_s).toString(), u"Mon titre"_s);

        // Supprimée avec sa copie de secours
        QVERIFY(airi.remove(id));
        QVERIFY(QDir(dir.path() + u"/sessions"_s).isEmpty());
    }

    // Une phrase pas comprise : Airi propose, l'utilisateur choisit ou la redit
    // autrement, et elle s'en souvient (sans qu'aucune langue soit écrite)
    void learnsWhatTheUserMeans()
    {
        QTemporaryDir dir;
        FakeActions actions;
        {
            Assistant airi(dir.path(), &actions);
            // Pas comprise : une liste d'actions, rien n'est fait
            const QString id = airi.send({}, u"flûbzorg de la lumière"_s);
            QVERIFY(actions.done.isEmpty());
            const QJsonArray messages = QJsonArray::fromVariantList(airi.messages(id));
            const QString offer = messages.last().toObject().value(u"content"_s).toString();
            QVERIFY(offer.contains(u"1. "_s));
            QVERIFY(offer.contains(u"Baisser la luminosité"_s));

            // Le choix d'un numéro : l'action est faite et la phrase retenue
            const int number = offer.section(u"Baisser la luminosité"_s, 0, 0).trimmed().section(u'\n', -1).section(u'.', 0, 0).toInt();
            QVERIFY(number > 0);
            airi.send(id, QString::number(number));
            QCOMPARE(actions.done, (QStringList { u"brightness.down:"_s }));
            actions.done.clear();
            // Elle comprend maintenant, sans rien demander
            airi.send(id, u"flûbzorg de la lumière"_s);
            QCOMPARE(actions.done, (QStringList { u"brightness.down:"_s }));
            actions.done.clear();

            // Redite autrement : la demande part et la première phrase est retenue
            airi.send(id, u"quelque chose de bizarre"_s);
            QVERIFY(actions.done.isEmpty());
            airi.send(id, u"monte le volume"_s);
            QCOMPARE(actions.done, (QStringList { u"volume.up:"_s }));
            actions.done.clear();
            airi.send(id, u"quelque chose de bizarre"_s);
            QCOMPARE(actions.done, (QStringList { u"volume.up:"_s }));
            actions.done.clear();

            // « non » : rien n'est retenu
            airi.send(id, u"un truc encore plus bizarre"_s);
            airi.send(id, u"non"_s);
            airi.send(id, u"un truc encore plus bizarre"_s);
            QVERIFY(actions.done.isEmpty());
        }
        // Gardé d'une session à l'autre, dans le fichier personnel
        {
            Assistant airi(dir.path(), &actions);
            airi.send({}, u"flûbzorg de la lumière"_s);
            QCOMPARE(actions.done, (QStringList { u"brightness.down:"_s }));
        }
        QVERIFY(QFile::exists(dir.filePath(u"learned.json"_s)));
    }

    // Éteindre ne se devine pas : redémarrer et éteindre ne s'apprennent pas
    void doesNotLearnPowerOff()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        const QString id = airi.send({}, u"bidule inconnu"_s);
        airi.send(id, u"éteins l'ordinateur"_s);
        airi.send(id, u"non"_s);
        QVERIFY(LearnedPhrases(dir.filePath(u"learned.json"_s)).list().isEmpty());
    }

    void sequences()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);

        // La suite attend le oui de ce qui demande confirmation
        const QString id = airi.send({}, u"redémarre et mets le volume à 30"_s);
        QVERIFY(actions.done.isEmpty());
        airi.send(id, u"oui"_s);
        QCOMPARE(actions.done, (QStringList { u"session.reboot:"_s, u"volume:30"_s }));
        actions.done.clear();

        // « dessus » : l'application de la demande d'avant, dans la phrase
        airi.send(id, u"ouvre Netflix et mets le focus dessus"_s);
        QCOMPARE(actions.done, (QStringList { u"app.open:Netflix"_s, u"spatial.focus:Netflix"_s }));
        actions.done.clear();
        // … ou dans la conversation
        airi.send(id, u"ouvre Steam"_s);
        airi.send(id, u"mets le focus dessus"_s);
        QCOMPARE(actions.done, (QStringList { u"app.open:Steam"_s, u"spatial.focus:Steam"_s }));
    }

    void requests()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);

        const QString id = airi.send({}, u"mets le volume à 30 et passe en mode sombre"_s);
        QCOMPARE(actions.done, QStringList({ u"volume:30"_s, u"theme.dark:"_s }));
        airi.send(id, u"baisse le son"_s);
        airi.send(id, u"mets plutôt 40"_s);
        airi.send(id, u"encore"_s);
        QCOMPARE(actions.done.mid(2), QStringList({ u"volume.down:"_s, u"volume:40"_s, u"volume:40"_s }));
        actions.done.clear();

        // Éteindre attend un « oui » ; autre chose l'abandonne
        airi.send(id, u"éteins l’ordinateur"_s);
        QVERIFY(actions.done.isEmpty());
        airi.send(id, u"non"_s);
        airi.send(id, u"oui"_s);
        QVERIFY(actions.done.isEmpty());
        airi.send(id, u"redémarre"_s);
        airi.send(id, u"oui"_s);
        QCOMPARE(actions.done, QStringList { u"session.reboot:"_s });
        actions.done.clear();
        // Un « oui » ne vaut que dans la conversation qui a demandé
        airi.send(id, u"éteins l’ordinateur"_s);
        airi.send({}, u"oui"_s);
        QVERIFY(actions.done.isEmpty());

        airi.send(id, u"ouvre office"_s);
        airi.send(id, u"2"_s);
        QCOMPARE(actions.done, QStringList({ u"app.open:office"_s, u"app.id:calc"_s }));
        actions.done.clear();

        // Rien n'est fait pour une phrase non comprise ou une commande shell
        airi.send(id, u"sudo rm -rf /"_s);
        QVERIFY(actions.done.isEmpty());
    }

    // Les demandes de la barre : une même conversation, et ce qu'Airi attend
    void askedFromElsewhere()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        AiriService service(&airi);

        QCOMPARE(service.Ask(u"active le bluetooth"_s).value(u"reply"_s).toString(), u"fait"_s);
        QVERIFY(service.Ask(u"éteins l’ordinateur"_s).value(u"awaiting"_s).toBool());
        QVERIFY(!service.Ask(u"oui"_s).value(u"awaiting"_s).toBool());
        QCOMPARE(actions.done.last(), u"session.poweroff:"_s);
        QCOMPARE(airi.sessions().size(), 1);

        QVERIFY(airi.remove(airi.sessions().first().toMap().value(u"id"_s).toString()));
        QCOMPARE(service.Ask(u"active le bluetooth"_s).value(u"reply"_s).toString(), u"fait"_s);
        QCOMPARE(airi.sessions().size(), 1);
    }

    // Une voix par langue : la plus proche, sinon l'anglais
    void voiceFollowsTheLanguage()
    {
        QCOMPARE(Voice(u"fr"_s).language(), u"fr"_s);
        QCOMPARE(Voice(u"fr_CA"_s).language(), u"fr"_s);
        QCOMPARE(Voice(u"en_GB"_s).language(), u"en"_s);
        QCOMPARE(Voice(u"de"_s).language(), u"en"_s);
    }

    void personality()
    {
        const QJsonObject lively = QJsonDocument::fromJson(
            R"({"traits": {"warmth": 0.9, "playfulness": 0.8, "teasing": 0.7}, "humor": {"enabled": true}})").object();
        const QTime noon(12, 0);
        for (const QString &language : { u"fr"_s, u"en"_s }) {
            Voice voice(language);
            Voice::Character plain;
            Voice::Character airi = Voice::character(lively, {}, {});

            // Chaque situation a une phrase, sobre ou non, sans trou
            for (const QString &situation : { u"greet"_s, u"thanks"_s, u"unknown"_s, u"cancelled"_s, u"how"_s,
                     u"who"_s, u"tired"_s, u"sad"_s, u"happy"_s, u"night"_s, u"bye"_s, u"joke"_s,
                     u"compliment"_s, u"love"_s, u"crisis"_s }) {
                for (const Voice::Character &character : { plain, airi }) {
                    const QStringList phrases = voice.phrases(situation, character, noon);
                    QVERIFY2(!phrases.isEmpty(), qPrintable(language + u' ' + situation));
                    for (const QString &phrase : phrases)
                        QVERIFY2(!phrase.contains(u'{'), qPrintable(phrase));
                }
            }
            // Le caractère élargit le répertoire ; une détresse ne change pas de ton
            QVERIFY(voice.phrases(u"greet"_s, airi, noon).size() > voice.phrases(u"greet"_s, plain, noon).size());
            QCOMPARE(voice.phrases(u"crisis"_s, airi, noon), voice.phrases(u"crisis"_s, plain, noon));
            QVERIFY(voice.phrases(u"crisis"_s, airi, noon).first().contains(u"3114"_s));
            // Jamais deux fois de suite la même
            QString last;
            for (int i = 0; i < 30; ++i) {
                const QString phrase = voice.say(u"greet"_s, airi, noon);
                QVERIFY(phrase != last);
                last = phrase;
            }
            // Sans humour, les actions restent sobres
            QVERIFY(voice.flourish(false, plain).isEmpty());
            airi.sessionMood = u"calme"_s;
            QVERIFY(!Voice::registers(airi, noon).contains(u"playful"_s));
        }
    }

    void newRequests()
    {
        IntentEngine engine;
        const auto first = [&engine](const char *text) {
            const QList<Intent> found = engine.analyze(QString::fromUtf8(text));
            return found.size() == 1 ? found.first().kind + u'=' + found.first().value : QString::number(found.size());
        };
        QCOMPARE(first("find my PDFs"), u"files.find=PDF"_s);
        QCOMPARE(first("trouve mes photos"), u"files.find=photos"_s);
        QCOMPARE(first("ouvre le fichier notes.txt"), u"file.open=notes.txt"_s);
        QCOMPARE(first("open budget.ods"), u"file.open=budget.ods"_s);
        QCOMPARE(first("ouvre le terminal"), u"app.open=terminal"_s);
        QCOMPARE(first("Prépare mon espace de travail."), u"workspace.prepare="_s);
        QCOMPARE(first("set up my workspace"), u"workspace.prepare="_s);
        QCOMPARE(first("ferme le terminal"), u"app.close=terminal"_s);
        QCOMPARE(first("close the editor"), u"app.close=editor"_s);
        QCOMPARE(first("ferme l'application Firefox"), u"app.close=Firefox"_s);
        QCOMPARE(first("Concentre-toi sur Firefox."), u"spatial.focus=Firefox"_s);
        QCOMPARE(first("agrandis le terminal"), u"spatial.focus=terminal"_s);
        QCOMPARE(first("maximize Firefox"), u"spatial.focus=Firefox"_s);
        QCOMPARE(first("Affiche Terminal à droite."), u"spatial.right=Terminal"_s);
        QCOMPARE(first("Donne plus de place à Editor."), u"spatial.larger=Editor"_s);
        QCOMPARE(first("Mets Firefox de côté."), u"spatial.dormant=Firefox"_s);
        QCOMPARE(first("réduis Firefox"), u"spatial.dormant=Firefox"_s);
        QCOMPARE(first("Ramène Firefox."), u"spatial.restore=Firefox"_s);
        QCOMPARE(first("Affiche mes applications ensemble."), u"spatial.coexist="_s);
        QCOMPARE(first("Mets Terminal en hibernation."), u"spatial.hibernate=Terminal"_s);
        QCOMPARE(first("verrouille la disposition"), u"spatial.lock="_s);
        QCOMPARE(first("unlock the layout"), u"spatial.unlock="_s);
        QCOMPARE(first("minimize Firefox"), u"spatial.dormant=Firefox"_s);
        QCOMPARE(first("give the editor more room"), u"spatial.larger=editor"_s);
        // Fautes courantes de conjugaison
        QCOMPARE(first("met files a droite"), u"spatial.right=files"_s);
        QCOMPARE(first("reduit firefox"), u"spatial.dormant=firefox"_s);
        QCOMPARE(first("met firefox de coté"), u"spatial.dormant=firefox"_s);
        QCOMPARE(first("agrandi firefox"), u"spatial.focus=firefox"_s);
        // Les demandes voisines gardent leur sens
        QCOMPARE(first("verrouille l'écran"), u"session.lock="_s);
        QVERIFY(!first("réduis le volume").startsWith("spatial."_L1));
        QCOMPARE(first("remets le son"), u"mute.off="_s);
        QCOMPARE(first("peux-tu me rappeler de sortir et de fermer à 18h"),
            u"reminder=de sortir et de fermer à 18h"_s);
        QCOMPARE(first("remind me to call in 5 minutes"), u"reminder=to call in 5 minutes"_s);
        QCOMPARE(first("mes rappels"), u"reminder.list="_s);
        QCOMPARE(first("annule le rappel 2"), u"reminder.cancel=2"_s);
    }

    void reminderMoments()
    {
        const QDateTime now(QDate(2026, 12, 9), QTime(17, 0));
        const auto check = [&now](const char *request, const QString &text, const QDateTime &when) {
            const Reminders::Reminder found = Reminders::parse(QString::fromUtf8(request), now);
            QCOMPARE(found.text, text);
            QCOMPARE(found.when, when);
        };
        const QDate today = now.date();
        const QDate tomorrow = today.addDays(1);
        check("de sortir le pain dans 10 minutes", u"sortir le pain"_s, now.addSecs(600));
        check("dans une heure d'appeler Léa", u"appeler Léa"_s, now.addSecs(3600));
        check("d'appeler à 18h30", u"appeler"_s, QDateTime(today, QTime(18, 30)));
        check("à 9h de payer 2 factures", u"payer 2 factures"_s, QDateTime(tomorrow, QTime(9, 0)));
        check("demain à midi d'arroser", u"arroser"_s, QDateTime(tomorrow, QTime(12, 0)));
        check("to call at 6pm", u"call"_s, QDateTime(today, QTime(18, 0)));
        check("to stretch in half an hour", u"stretch"_s, now.addSecs(1800));
        check("de sortir", u"sortir"_s, QDateTime());
        check("à 99h de rien", u"rien"_s, QDateTime());
    }

    void remindersAndWorkspace()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        Reminders reminders(dir.path());

        const QString id = airi.send({}, u"rappelle-moi dans 10 minutes de boire"_s);
        QList<Reminders::Reminder> list;
        QVERIFY(reminders.list(&list));
        QCOMPARE(list.size(), 1);
        QVERIFY(reminders.takeDue(QDateTime::currentDateTime()).isEmpty());
        QCOMPARE(reminders.takeDue(QDateTime::currentDateTime().addSecs(700)).size(), 1);
        QVERIFY(reminders.list(&list));
        QVERIFY(list.isEmpty());
        airi.send(id, u"rappelle-moi à 8h de partir"_s);
        airi.send(id, u"annule le rappel 1"_s);
        QVERIFY(reminders.list(&list));
        QVERIFY(list.isEmpty());

        airi.send(id, u"prépare mon espace de travail"_s);
        QCOMPARE(actions.done, QStringList({ u"app.open:editor"_s, u"app.open:terminal"_s }));
        actions.done.clear();
        airi.send(id, u"/travail files, notes"_s);
        airi.send(id, u"prépare mon espace de travail"_s);
        QCOMPARE(actions.done, QStringList({ u"app.open:files"_s, u"app.open:notes"_s }));
        actions.done.clear();

        // Mal tapé : on confirme avant de fermer
        airi.send(id, u"fereme le terminal"_s);
        QVERIFY(actions.done.isEmpty());
        airi.send(id, u"oui"_s);
        QCOMPARE(actions.done, QStringList { u"app.close:terminal"_s });
    }

    // « /home/haru/Downloads » n'est pas une commande : c'est un chemin à ouvrir
    void aPathIsNotACommand()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        const QString id = airi.send({}, u"/home/haru/Downloads"_s);
        QVERIFY2(!id.isEmpty(), qPrintable(airi.error()));
        QCOMPARE(actions.done, QStringList { u"path.open:/home/haru/Downloads"_s });
        actions.done.clear();
        // Un dossier d'un seul mot est aussi un chemin ; une commande inconnue est refusée
        QVERIFY(!airi.send({}, u"/tmp"_s).isEmpty());
        QVERIFY(airi.send({}, u"/inconnue"_s).isEmpty());
        // Une vraie commande reste une commande
        QVERIFY(!airi.send({}, u"/aide"_s).isEmpty());
    }

    // Ce que la barre « Demande » confie à Airi
    void fromTheAskBar()
    {
        const IntentEngine engine;
        QVERIFY(engine.understands(u"retiens ceci : code en C++"_s));
        QVERIFY(engine.understands(u"/rappels"_s));
        QVERIFY(engine.understands(u"bonjour"_s));
        // Un chemin s'ouvre (Lieux pour un dossier) ; un mot quelconque reste une recherche
        QVERIFY(engine.understands(u"/home/haru"_s));
        QVERIFY(engine.understands(u"~/Downloads/archnashi"_s));
        QVERIFY(!engine.understands(u"rapport annuel"_s));
        const QVariantList requests = engine.requests(u"ferme le terminal"_s);
        QCOMPARE(requests.size(), 1);
        QCOMPARE(requests.first().toMap().value(u"kind"_s).toString(), u"app.close"_s);

        // Retirer un rappel précis, pas son voisin
        QTemporaryDir dir;
        Reminders reminders(dir.path());
        const QDateTime soon = QDateTime::currentDateTime().addSecs(600);
        QVERIFY(reminders.add({ soon, u"un"_s }));
        QVERIFY(reminders.add({ soon, u"deux"_s }));
        QVERIFY(reminders.remove({ QDateTime::fromSecsSinceEpoch(soon.toSecsSinceEpoch()), u"deux"_s }));
        QList<Reminders::Reminder> left;
        QVERIFY(reminders.list(&left));
        QCOMPARE(left.size(), 1);
        QCOMPARE(left.first().text, u"un"_s);
    }

    void talkingDoesNothing()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        const QString id = airi.send({}, u"bonjour, comment ça va ?"_s);
        QCOMPARE(airi.messages(id).last().toMap().value(u"content"_s).toString().count(u'\n'), 1);
        airi.send(id, u"je suis très fatiguée"_s);
        airi.send(id, u"i want to die"_s);
        QVERIFY(airi.messages(id).last().toMap().value(u"content"_s).toString().contains(u"988"_s));
        QVERIFY(actions.done.isEmpty());
    }

    void unreadableFileIsKept()
    {
        QTemporaryDir dir;
        write(dir.path() + u"/memory.json"_s, "pas du JSON");
        Assistant airi(dir.path());
        QVERIFY(!airi.addFact(u"nouveau"_s));
        QCOMPARE(read(dir.path() + u"/memory.json"_s), QByteArray("pas du JSON"));
        QVERIFY(!airi.remove(u"../memory"_s));
        QVERIFY(QFile::exists(dir.path() + u"/memory.json"_s));
    }

    void oldFolderThenExport()
    {
        QTemporaryDir old;
        QTemporaryDir dir;
        oldInstall(old.path());
        Assistant airi(dir.path());
        QVERIFY(airi.addFact(u"Déjà là"_s));

        const QVariantMap preview = airi.previewImport(old.path());
        QCOMPARE(preview.value(u"sessions_new"_s).toInt(), 1);
        QCOMPARE(preview.value(u"facts_new"_s).toInt(), 1);
        QCOMPARE(preview.value(u"profile_files"_s).toInt(), 2);

        // Sans le profil
        QCOMPARE(airi.importFrom(old.path(), false).value(u"sessions_added"_s).toInt(), 1);
        QVERIFY(!QFile::exists(dir.path() + u"/identity.json"_s));
        QCOMPARE(airi.facts(), QStringList({ u"Déjà là"_s, u"Aime le thé"_s }));
        QCOMPARE(airi.sessions(u"elephant"_s).size(), 1);
        // Une seconde fois : rien en double
        QCOMPARE(airi.importFrom(old.path(), true).value(u"sessions_added"_s).toInt(), 0);
        QCOMPARE(airi.facts().size(), 2);
        QCOMPARE(airi.name(), u"A.I.R.I."_s);
        QVERIFY(read(dir.path() + u"/identity.json"_s).contains("extra"));

        // Les champs d'Airi Mini sont conservés
        const QString exported = dir.path() + u"/export.json"_s;
        QVERIFY(airi.exportTo(exported));
        const QJsonObject bundle = QJsonDocument::fromJson(read(exported)).object();
        QCOMPARE(bundle.value("format"_L1).toString(), u"airi-mini-export"_s);
        QCOMPARE(bundle.value("sessions"_L1).toArray().first().toObject().value("summary"_L1).toString(), u"gardé"_s);
        QVERIFY(bundle.value("profile"_L1).toObject().contains("config/personality.json"_L1));

        QTemporaryDir other;
        Assistant fresh(other.path());
        QCOMPARE(fresh.importFrom(exported, true).value(u"profile_files"_s).toInt(), 2);
    }

    void badImportWritesNothing()
    {
        QTemporaryDir dir;
        Assistant airi(dir.path());
        const QString path = dir.path() + u"/bad.json"_s;
        write(path, R"({"format": "airi-mini-export", "version": 1, "memory": ["ok"],
                        "sessions": [{"id": "../../evil", "messages": []}]})");
        QVERIFY(airi.importFrom(path, true).contains(u"error"_s));
        QVERIFY(airi.facts().isEmpty());
        write(path, R"({"format": "airi-mini-export", "version": 1,
                        "profile": {"data/../../evil.json": {}}})");
        QVERIFY(airi.importFrom(path, true).contains(u"error"_s));
    }
};

QTEST_GUILESS_MAIN(TestAiri)
#include "tst_airi.moc"
