#include "editorio.h"
#include "syntaxhighlighter.h"

#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTest>
#include <QAbstractTextDocumentLayout>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>

namespace {

QByteArray contents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void put(const QString &path, const QByteArray &data)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(data);
}

// Couleur appliquée au caractère « at » de la ligne « block »
QColor colorAt(const QTextDocument &document, int block, int at)
{
    const QTextBlock b = document.findBlockByNumber(block);
    for (const QTextLayout::FormatRange &range : b.layout()->formats()) {
        if (at >= range.start && at < range.start + range.length)
            return range.format.foreground().color();
    }
    return {};
}

} // namespace

class TestEditor : public QObject
{
    Q_OBJECT

private slots:
    void keepsEncodingAndLineEndings()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("windows.txt"));
        put(path, "\xEF\xBB\xBF" "un\r\ndeux é\r\n");

        const auto file = EditorIO::read(path);
        QVERIFY(file.error.isEmpty());
        QCOMPARE(file.encoding, QStringLiteral("UTF-8 BOM"));
        QVERIFY(file.crlf);
        QCOMPARE(file.text, QStringLiteral("un\ndeux é\n"));
        QVERIFY(file.modified > 0);

        const auto written = EditorIO::write(path, file.text + QStringLiteral("trois\n"), file.encoding, file.crlf);
        QVERIFY(written.error.isEmpty());
        QCOMPARE(contents(path), QByteArray("\xEF\xBB\xBF" "un\r\ndeux \xC3\xA9\r\ntrois\r\n"));
    }

    void readsLatin1AndSwitchesWhenNeeded()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("ancien.txt"));
        put(path, "caf\xE9\n");

        const auto file = EditorIO::read(path);
        QCOMPARE(file.encoding, QStringLiteral("ISO-8859-1"));
        QCOMPARE(file.text, QStringLiteral("café\n"));

        QCOMPARE(EditorIO::write(path, QStringLiteral("thé\n"), file.encoding, false).encoding,
            QStringLiteral("ISO-8859-1"));
        QCOMPARE(contents(path), QByteArray("th\xE9\n"));

        // Le japonais ne tient pas en Latin-1 : passage en UTF-8
        const auto written = EditorIO::write(path, QStringLiteral("日本語\n"), file.encoding, false);
        QVERIFY(written.error.isEmpty());
        QCOMPARE(written.encoding, QStringLiteral("UTF-8"));
        QCOMPARE(QString::fromUtf8(contents(path)), QStringLiteral("日本語\n"));
    }

    void refusesBinaryAndFolders()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("image.bin"));
        put(path, QByteArray("PNG\0\0\x01", 6));
        QVERIFY(!EditorIO::read(path).error.isEmpty());
        QVERIFY(!EditorIO::read(dir.path()).error.isEmpty());
        QVERIFY(!EditorIO::read(dir.filePath(QStringLiteral("absent"))).error.isEmpty());
        QCOMPARE(EditorIO::modifiedTime(dir.filePath(QStringLiteral("absent"))), -1);
    }

    void keepsPermissions()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("script.sh"));
        put(path, "#!/bin/sh\n");
        QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QVERIFY(EditorIO::write(path, QStringLiteral("#!/bin/sh\necho ok\n"), QStringLiteral("UTF-8"), false).error.isEmpty());
        QVERIFY(QFile::permissions(path) & QFile::ExeOwner);
    }

    void detectsLanguages()
    {
        QCOMPARE(EditorIO::languageFor(QStringLiteral("/a/main.cpp")), QStringLiteral("C / C++"));
        QCOMPARE(EditorIO::languageFor(QStringLiteral("CMakeLists.txt")), QStringLiteral("CMake"));
        QCOMPARE(EditorIO::languageFor(QStringLiteral("org.nashi.Editor.desktop.in")), QStringLiteral("Configuration"));
        QCOMPARE(EditorIO::languageFor(QStringLiteral("Main.qml")), QStringLiteral("QML"));
        QCOMPARE(EditorIO::languageFor(QStringLiteral("README")), QStringLiteral("Texte"));
        QCOMPARE(EditorIO::languageFor(QStringLiteral("PKGBUILD")), QStringLiteral("Shell"));
        for (const QString &name : { "a.py", "a.rs", "a.sh", "a.json", "a.md", "a.css", "a.html", "a.js" })
            QVERIFY(EditorIO::languages().contains(EditorIO::languageFor(name)));
    }

    void highlightsAcrossLines()
    {
        QTextDocument document;
        // Sans mise en page, le document ne signale pas ses changements
        // (le TextArea de l'app en a toujours une)
        document.documentLayout();
        SyntaxHighlighter highlighter(&document);
        highlighter.setLanguage(QStringLiteral("C / C++"));
        // QSyntaxHighlighter colore une première fois au retour dans la boucle
        QTest::qWait(1);
        document.setPlainText(QStringLiteral("int a = 42; /* début\nsuite */ return \"// pas un commentaire\";"));

        const QColor keyword = SyntaxHighlighter::color(SyntaxHighlighter::Keyword, true);
        const QColor comment = SyntaxHighlighter::color(SyntaxHighlighter::Comment, true);
        const QColor string = SyntaxHighlighter::color(SyntaxHighlighter::String, true);
        const QColor number = SyntaxHighlighter::color(SyntaxHighlighter::Number, true);
        QCOMPARE(colorAt(document, 0, 0), keyword);
        QCOMPARE(colorAt(document, 0, 8), number);
        QCOMPARE(colorAt(document, 0, 15), comment);
        QCOMPARE(colorAt(document, 1, 0), comment);
        QCOMPARE(colorAt(document, 1, 9), keyword);
        QCOMPARE(colorAt(document, 1, 20), string);

        // Mode clair : mêmes catégories, autres couleurs
        highlighter.setDark(false);
        QCOMPARE(colorAt(document, 1, 0), SyntaxHighlighter::color(SyntaxHighlighter::Comment, false));

        // « Texte » : plus aucune couleur
        highlighter.setLanguage(QStringLiteral("Texte"));
        QVERIFY(!colorAt(document, 0, 0).isValid());
    }

    void highlightsPythonDocstrings()
    {
        QTextDocument document;
        // Sans mise en page, le document ne signale pas ses changements
        // (le TextArea de l'app en a toujours une)
        document.documentLayout();
        SyntaxHighlighter highlighter(&document);
        highlighter.setLanguage(QStringLiteral("Python"));
        QTest::qWait(1);
        document.setPlainText(QStringLiteral("def f():\n    \"\"\"Texte \\\"\"\" encore\n    fin\"\"\"\n    return None"));
        const QColor string = SyntaxHighlighter::color(SyntaxHighlighter::String, true);
        QCOMPARE(colorAt(document, 1, 4), string);
        QCOMPARE(colorAt(document, 1, 20), string);
        QCOMPARE(colorAt(document, 2, 4), string);
        QCOMPARE(colorAt(document, 3, 4), SyntaxHighlighter::color(SyntaxHighlighter::Keyword, true));
    }
};

QTEST_MAIN(TestEditor)
#include "tst_editor.moc"
