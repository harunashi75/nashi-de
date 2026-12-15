#include "odtfile.h"
#include "pagedocument.h"
#include "zipfile.h"

#include <QFile>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickTextDocument>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextCursor>

using namespace Qt::StringLiterals;
using Block = Odt::Block;

class PageTest : public QObject
{
    Q_OBJECT

    // Un TextEdit comme celui de la fenêtre
    QObject *textEdit(QQmlEngine &engine)
    {
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nTextEdit { textFormat: TextEdit.RichText }", {});
        return component.create();
    }

private slots:
    void allerRetour()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath(u"a.odt"_s);
        Odt::Text text;
        text.blocks = {
            { Block::Title, { { u"Histoire"_s, false, false } } },
            { Block::Paragraph, { { u"Avant "_s, false, false }, { u"les cités"_s, true, false },
                                  { u" et  "_s, false, false }, { u"les forges"_s, true, true } } },
            { Block::Heading, { { u"Armes & <boucliers>"_s, false, false } } },
            { Block::Item, { { u"un"_s, false, false } } },
            { Block::Item, { { u"deux\nlignes"_s, false, true } } },
            { Block::Paragraph, {} },
        };
        QVERIFY(Odt::write(path, text));

        Odt::Text back;
        QVERIFY(Odt::read(path, back));
        QVERIFY(back.ours);
        QVERIFY(back.complete);
        QCOMPARE(back.blocks.size(), text.blocks.size());
        for (int i = 0; i < text.blocks.size(); ++i) {
            QCOMPARE(back.blocks.at(i).kind, text.blocks.at(i).kind);
            QCOMPARE(back.blocks.at(i).text(), text.blocks.at(i).text());
        }
        QCOMPARE(back.blocks.at(1).runs.size(), 4);
        QVERIFY(back.blocks.at(1).runs.at(1).bold);
        QVERIFY(back.blocks.at(1).runs.at(3).bold && back.blocks.at(1).runs.at(3).italic);
        QVERIFY(back.blocks.at(4).runs.first().italic);
    }

    void unTableauEmpecheLaReecriture()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath(u"autre.odt"_s);
        const QByteArray content = "<?xml version=\"1.0\"?>"
            "<office:document-content xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\""
            " xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\""
            " xmlns:table=\"urn:oasis:names:tc:opendocument:xmlns:table:1.0\"><office:body><office:text>"
            "<text:h text:outline-level=\"1\">Titre</text:h><text:p>Texte</text:p>"
            "<table:table><table:table-row><table:table-cell><text:p>x</text:p></table:table-cell></table:table-row></table:table>"
            "</office:text></office:body></office:document-content>";
        const QByteArray zip = Zip::zipped({ { "mimetype", "application/vnd.oasis.opendocument.text" },
                                             { "content.xml", content } });
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(zip);
        file.close();

        Odt::Text text;
        QVERIFY(Odt::read(path, text));
        QVERIFY(!text.ours);
        QVERIFY(!text.complete);
        QCOMPARE(text.blocks.size(), 2);
        QCOMPARE(text.blocks.first().kind, Block::Title);
    }

    void laPageSeGarde()
    {
        QTemporaryDir folder;
        QQmlEngine engine;
        QScopedPointer<QObject> edit(textEdit(engine));
        QVERIFY(edit);
        PageDocument page;
        page.attach(edit.data());
        page.create(QString(), folder.path());
        QVERIFY(page.titleEmpty());
        QVERIFY(page.bodyStart() > 0);

        auto *doc = edit->property("textDocument").value<QQuickTextDocument *>()->textDocument();
        QTextCursor cursor(doc);
        cursor.insertText(u"Mon histoire"_s);
        cursor.movePosition(QTextCursor::NextBlock);
        cursor.insertText(u"Un mot important ici"_s);
        QVERIFY(!page.titleEmpty());
        QCOMPARE(page.words(), 6);

        // « important » en gras
        page.apply(u"gras"_s, 12 + 1 + 7, 12 + 1 + 16);
        // Le titre n'a jamais été touché : « Mon histoire »
        page.flush();
        QVERIFY(page.onDisk());
        QCOMPARE(page.name(), u"Mon histoire"_s);

        Odt::Text back;
        QVERIFY(Odt::read(page.url().toLocalFile(), back));
        QCOMPARE(back.blocks.size(), 2);
        QCOMPARE(back.blocks.at(0).kind, Block::Title);
        QCOMPARE(back.blocks.at(1).text(), u"Un mot important ici"_s);
        QCOMPARE(back.blocks.at(1).runs.size(), 3);
        QVERIFY(back.blocks.at(1).runs.at(1).bold);
        QCOMPARE(back.blocks.at(1).runs.at(1).text, u"important"_s);

        // La liste, puis rien
        page.apply(u"liste"_s, 14, 14);
        QCOMPARE(doc->findBlock(14).textList() != nullptr, true);
        QVERIFY(page.enter(14) == false);
        page.apply(u"liste"_s, 14, 14);
        QVERIFY(doc->findBlock(14).textList() == nullptr);

        // Un sous-titre, puis Entrée en fin de ligne : le texte suit
        page.apply(u"titre"_s, 14, 14);
        QCOMPARE(doc->findBlock(14).blockFormat().headingLevel(), 2);
        const int end = doc->findBlock(14).position() + doc->findBlock(14).length() - 1;
        QVERIFY(page.enter(end));
        QCOMPARE(doc->blockCount(), 3);
        QCOMPARE(doc->lastBlock().blockFormat().headingLevel(), 0);

        // « - » puis une espace, tapés : une liste
        cursor.setPosition(doc->lastBlock().position());
        cursor.insertText(u"-"_s);
        cursor.insertText(u" "_s);
        QTRY_VERIFY(doc->lastBlock().textList() != nullptr);
        QCOMPARE(doc->lastBlock().text(), QString());
        cursor.setPosition(doc->lastBlock().position());
        cursor.insertText(u"#"_s);
        cursor.insertText(u" "_s);
        QTRY_COMPARE(doc->lastBlock().blockFormat().headingLevel(), 1);
        QVERIFY(doc->lastBlock().textList() == nullptr);
        cursor.setPosition(doc->lastBlock().position());
        cursor.insertText(u"fin"_s);

        // Rouverte, la page est la même
        page.flush();
        // NASHI_KEEP_ODT=/chemin/essai.odt : garder ce fichier, pour l'ouvrir dans LibreOffice
        if (const QByteArray keep = qgetenv("NASHI_KEEP_ODT"); !keep.isEmpty())
            QFile::copy(page.url().toLocalFile(), QString::fromLocal8Bit(keep));
        PageDocument again;
        QScopedPointer<QObject> second(textEdit(engine));
        again.attach(second.data());
        QVERIFY(again.open(page.url()));
        QCOMPARE(second->property("textDocument").value<QQuickTextDocument *>()->textDocument()->blockCount(), 3);
    }
};

QTEST_MAIN(PageTest)
#include "tst_page.moc"
