// Les traductions (B5.10) : chaque catalogue du dépôt garde les mêmes %1 que
// le français, le bon nombre de pluriels et des textes de longueur sensée ;
// l'anglais, langue de repli, est complet ; une langue sans catalogue se
// lit en anglais ; et tout est dans le programme, sans réseau.
#include "language.h"
#include "translations.h"

#include <QCoreApplication>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QTest>
#include <QTranslator>
#include <QXmlStreamReader>

using namespace Qt::StringLiterals;

namespace {

struct Message {
    QString context;
    QString source;
    bool numerus = false;
    bool unfinished = false;
    QStringList translations;   // une, ou une par forme du pluriel
};

struct Catalog {
    QString language;           // « en », « fr »…
    QList<Message> messages;
};

// Un catalogue .ts ; les entrées retirées du code (vanished, obsolete) sont laissées
Catalog read(const QString &path)
{
    Catalog catalog;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return catalog;
    QXmlStreamReader xml(&file);
    QString context;
    Message message;
    bool skip = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            const auto name = xml.name();
            if (name == "TS"_L1) {
                catalog.language = xml.attributes().value("language"_L1).toString().section(u'_', 0, 0);
            } else if (name == "name"_L1) {
                context = xml.readElementText();
            } else if (name == "message"_L1) {
                message = { context, {}, xml.attributes().value("numerus"_L1) == "yes"_L1, false, {} };
                skip = false;
            } else if (name == "source"_L1) {
                message.source = xml.readElementText();
            } else if (name == "translation"_L1) {
                const auto type = xml.attributes().value("type"_L1);
                skip = type == "vanished"_L1 || type == "obsolete"_L1;
                message.unfinished = type == "unfinished"_L1;
                if (!message.numerus)
                    message.translations.append(xml.readElementText());
            } else if (name == "numerusform"_L1) {
                message.translations.append(xml.readElementText());
            }
        } else if (xml.isEndElement() && xml.name() == "message"_L1 && !skip) {
            catalog.messages.append(message);
        }
    }
    return catalog;
}

QStringList catalogs()
{
    QStringList paths;
    QDirIterator it(QStringLiteral(NASHI_SOURCE_DIR), { u"*.ts"_s }, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        // Le dossier de construction et les maquettes ne sont pas des catalogues
        if (path.contains(u"/build"_s) || path.contains(u"/design/"_s) || !path.contains(u"/i18n/"_s))
            continue;
        paths.append(path);
    }
    paths.sort();
    return paths;
}

// %1 à %99, sans compter %n (le nombre d'un pluriel)
QMultiHash<QString, int> placeholders(const QString &text)
{
    static const QRegularExpression pattern(u"%(\\d{1,2})"_s);
    QMultiHash<QString, int> found;
    auto it = pattern.globalMatch(text);
    while (it.hasNext())
        found.insert(it.next().captured(0), 1);
    return found;
}

QSet<QString> placeholderSet(const QString &text)
{
    const auto found = placeholders(text);
    return QSet<QString>(found.keyBegin(), found.keyEnd());
}

// Les formes du pluriel de Qt (lupdate), par langue ; une langue absente
// n'est pas vérifiée
int pluralForms(const QString &language)
{
    static const QHash<QString, int> forms {
        { u"en"_s, 2 }, { u"fr"_s, 2 }, { u"de"_s, 2 }, { u"es"_s, 2 }, { u"it"_s, 2 },
        { u"pt"_s, 2 }, { u"nl"_s, 2 }, { u"sv"_s, 2 }, { u"ja"_s, 1 }, { u"zh"_s, 1 },
        { u"ko"_s, 1 }, { u"tr"_s, 1 }, { u"ru"_s, 3 }, { u"uk"_s, 3 }, { u"pl"_s, 3 },
        { u"cs"_s, 3 }, { u"ar"_s, 6 },
    };
    return forms.value(language, 0);
}

}

class TranslationsTest : public QObject
{
    Q_OBJECT

private slots:
    void catalogs_are_consistent_data()
    {
        QTest::addColumn<QString>("path");
        const QStringList paths = catalogs();
        QVERIFY(paths.size() >= 20);
        for (const QString &path : paths)
            QTest::newRow(qPrintable(path.mid(qsizetype(strlen(NASHI_SOURCE_DIR)) + 1))) << path;
    }

    void catalogs_are_consistent()
    {
        QFETCH(QString, path);
        const Catalog catalog = read(path);
        QVERIFY2(!catalog.language.isEmpty(), "langue absente de l'en-tête");
        // Le français est la langue source : son catalogue ne porte que les pluriels
        const bool source = catalog.language == "fr"_L1;
        QStringList problems;
        QStringList longTexts;
        for (const Message &message : catalog.messages) {
            if (message.unfinished)
                continue;
            const QString where = message.context + u" « "_s + message.source + u" »"_s;
            const QSet<QString> expected = placeholderSet(message.source);

            if (message.numerus) {
                const int forms = pluralForms(catalog.language);
                if (forms && message.translations.size() != forms)
                    problems.append(where + u" : %1 formes au lieu de %2"_s.arg(message.translations.size()).arg(forms));
                bool count = false;
                for (const QString &form : message.translations) {
                    if (form.trimmed().isEmpty())
                        problems.append(where + u" : une forme du pluriel est vide"_s);
                    if (placeholderSet(form) != expected)
                        problems.append(where + u" : « "_s + form + u" » n'a pas les mêmes %1"_s);
                    count = count || form.contains(u"%n"_s) || form.contains(u"%Ln"_s);
                }
                // Le nombre peut s'écrire en toutes lettres au singulier (« one
                // file »), pas partout
                if (!count && message.source.contains(u"%n"_s))
                    problems.append(where + u" : %n n'apparaît dans aucune forme"_s);
                continue;
            }

            if (source)
                continue;
            const QString text = message.translations.value(0);
            if (text.isEmpty()) {
                problems.append(where + u" : traduction vide"_s);
                continue;
            }
            if (placeholderSet(text) != expected)
                problems.append(where + u" : « "_s + text + u" » n'a pas les mêmes %1"_s);
            // Un texte plus de trois fois plus long : sûrement une erreur
            // (une phrase collée à la place d'une autre) ; plus de deux
            // fois : à vérifier dans l'interface
            const qsizetype limit = message.source.size();
            if (text.size() > 3 * limit + 20)
                problems.append(where + u" : « "_s + text + u" » est bien trop long"_s);
            else if (text.size() > 2 * limit + 12)
                longTexts.append(where + u" → « "_s + text + u" »"_s);
        }
        for (const QString &text : std::as_const(longTexts))
            qInfo().noquote() << "long, à vérifier :" << text;
        QVERIFY2(problems.isEmpty(), qPrintable(u"\n"_s + problems.join(u'\n')));
    }

    // L'anglais sert de repli à toute langue sans catalogue : il doit être complet
    void english_is_complete()
    {
        QStringList missing;
        for (const QString &path : catalogs()) {
            const Catalog catalog = read(path);
            if (catalog.language != "en"_L1)
                continue;
            for (const Message &message : catalog.messages) {
                if (message.unfinished)
                    missing.append(QFileInfo(path).fileName() + u" : "_s + message.context + u" « "_s
                                   + message.source + u" »"_s);
            }
        }
        QVERIFY2(missing.isEmpty(), qPrintable(u"pas encore traduit :\n"_s + missing.join(u'\n')));
    }

    // Une langue sans catalogue (allemand, japonais) se lit en anglais ; le
    // français est la source
    void fallback_is_english()
    {
        auto &app = *QCoreApplication::instance();
        const auto desktop = [] { return QCoreApplication::translate("FileBrowser", "Bureau"); };

        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        Nashi::loadTranslations(app, u"nashi-test"_s);
        QCOMPARE(desktop(), u"Desktop"_s);

        QLocale::setDefault(QLocale(QLocale::Japanese, QLocale::Japan));
        Nashi::reloadTranslations(app, u"nashi-test"_s);
        QCOMPARE(desktop(), u"Desktop"_s);

        QLocale::setDefault(QLocale(QLocale::French, QLocale::Canada));
        Nashi::reloadTranslations(app, u"nashi-test"_s);
        QCOMPARE(desktop(), u"Bureau"_s);

        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
        Nashi::reloadTranslations(app, u"nashi-test"_s);
        QCOMPARE(desktop(), u"Desktop"_s);
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        Nashi::reloadTranslations(app, u"nashi-test"_s);
    }

    // Les pluriels, tels que l'interface les montre : 0 est singulier en
    // français, pluriel en anglais
    void plurals_follow_each_language()
    {
        const char *context = "AiriLight";
        const char *text = "Airi : %n notification(s) en attente";
        QTranslator english, french;
        QVERIFY(english.load(QStringLiteral(NASHI_BINARY_DIR "/nashi-desktop_en.qm")));
        QVERIFY(french.load(QStringLiteral(NASHI_BINARY_DIR "/nashi-desktop_fr.qm")));

        QCOMPARE(english.translate(context, text, nullptr, 1), u"Airi: %n notification waiting"_s);
        QCOMPARE(english.translate(context, text, nullptr, 0), u"Airi: %n notifications waiting"_s);
        QCOMPARE(english.translate(context, text, nullptr, 3), u"Airi: %n notifications waiting"_s);
        QVERIFY(!french.translate(context, text, nullptr, 0).contains(u"notifications"_s));
        QVERIFY(!french.translate(context, text, nullptr, 1).contains(u"notifications"_s));
        QVERIFY(french.translate(context, text, nullptr, 2).contains(u"notifications"_s));
    }

    // Hors ligne : les catalogues sont dans le programme (ressources Qt),
    // rien n'est téléchargé ni lu ailleurs
    void catalogs_are_built_in()
    {
        const QStringList languages = Nashi::interfaceLanguages();
        QVERIFY(languages.contains(u"en"_s));
        for (const QString &language : languages) {
            if (language == "fr"_L1)
                continue;
            const QString path = u":/i18n/nashi-kit_"_s + language + u".qm"_s;
            QVERIFY2(QFile::exists(path), qPrintable(path));
        }
        QTranslator kit;
        QVERIFY(kit.load(u":/i18n/nashi-kit_en.qm"_s));
        QCOMPARE(kit.translate("FileBrowser", "Bureau"), u"Desktop"_s);
    }
};

QTEST_GUILESS_MAIN(TranslationsTest)
#include "tst_translations.moc"
