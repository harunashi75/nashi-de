#include "editorio.h"
#include "syntaxhighlighter.h"

#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QDir>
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
        for (const char *name : { "a.py", "a.rs", "a.sh", "a.json", "a.md", "a.css", "a.html", "a.js" })
            QVERIFY(EditorIO::languages().contains(EditorIO::languageFor(QString::fromLatin1(name))));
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

        const QColor Accent(0xc48ad0);
        highlighter.setAccent(Accent);
        const QColor keyword = SyntaxHighlighter::color(SyntaxHighlighter::Keyword, true, Accent);
        const QColor comment = SyntaxHighlighter::color(SyntaxHighlighter::Comment, true, Accent);
        const QColor string = SyntaxHighlighter::color(SyntaxHighlighter::String, true, Accent);
        const QColor number = SyntaxHighlighter::color(SyntaxHighlighter::Number, true, Accent);
        QCOMPARE(colorAt(document, 0, 0), keyword);
        QCOMPARE(colorAt(document, 0, 8), number);
        QCOMPARE(colorAt(document, 0, 15), comment);
        QCOMPARE(colorAt(document, 1, 0), comment);
        QCOMPARE(colorAt(document, 1, 9), keyword);
        QCOMPARE(colorAt(document, 1, 20), string);

        // Mode clair : mêmes catégories, autres couleurs
        highlighter.setDark(false);
        QCOMPARE(colorAt(document, 1, 0), SyntaxHighlighter::color(SyntaxHighlighter::Comment, false, Accent));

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
        const QColor Accent(0xc48ad0);
        highlighter.setAccent(Accent);
        const QColor string = SyntaxHighlighter::color(SyntaxHighlighter::String, true, Accent);
        QCOMPARE(colorAt(document, 1, 4), string);
        QCOMPARE(colorAt(document, 1, 20), string);
        QCOMPARE(colorAt(document, 2, 4), string);
        QCOMPARE(colorAt(document, 3, 4), SyntaxHighlighter::color(SyntaxHighlighter::Keyword, true, Accent));
    }

    void commentsAndIndents()
    {
        QCOMPARE(EditorIO::commentToken(QStringLiteral("Python")), QStringLiteral("#"));
        QCOMPARE(EditorIO::commentToken(QStringLiteral("QML")), QStringLiteral("//"));
        QCOMPARE(EditorIO::commentToken(QStringLiteral("Texte")), QString());

        const QString unit = QStringLiteral("    ");
        QCOMPARE(EditorIO::newLineIndent(QStringLiteral("    x = 1"), unit), QStringLiteral("    "));
        QCOMPARE(EditorIO::newLineIndent(QStringLiteral("\tif (a) {  "), unit), QStringLiteral("\t    "));
        QCOMPARE(EditorIO::newLineIndent(QStringLiteral("def f():"), unit), QStringLiteral("    "));
        QCOMPARE(EditorIO::newLineIndent(QStringLiteral("  items = ["), unit), QStringLiteral("      "));
        QCOMPARE(EditorIO::newLineIndent(QString(), unit), QString());
    }

    void ranksPaletteEntries()
    {
        // Lettres dans l'ordre ; ni « mc » ni rien de manquant
        QVERIFY(EditorIO::fuzzyScore(QStringLiteral("main.cpp"), QStringLiteral("mcp")) > 0);
        QCOMPARE(EditorIO::fuzzyScore(QStringLiteral("main.cpp"), QStringLiteral("pm")), -1.0);
        // Un début de mot vaut mieux qu'une lettre au milieu
        QVERIFY(EditorIO::fuzzyScore(QStringLiteral("src/view.qml"), QStringLiteral("v"))
                > EditorIO::fuzzyScore(QStringLiteral("src/move.qml"), QStringLiteral("v")));

        const QStringList texts { QStringLiteral("README.md"), QStringLiteral("editorio.cpp src"),
                                  QStringLiteral("editorbackend.cpp src"), QStringLiteral("Main.qml qml") };
        // Les espaces de la requête sont ignorés, la casse aussi
        QCOMPARE(EditorIO::rank(texts, QStringLiteral("Edit IO"), 10), QList<int>({ 1 }));
        QCOMPARE(EditorIO::rank(texts, QStringLiteral("edit"), 10), QList<int>({ 1, 2 }));
        QCOMPARE(EditorIO::rank(texts, QStringLiteral("e"), 2).size(), 2);
        QVERIFY(EditorIO::rank(texts, QStringLiteral("zzz"), 10).isEmpty());
    }

    void buildsTheProjectTree()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("src/deep")));
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("docs")));
        for (const char *name : { "src/a.cpp", "src/deep/b.cpp", "README.md", ".hidden" }) {
            QFile file(dir.filePath(QString::fromLatin1(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const auto names = [](const QVariantList &rows) {
            QStringList result;
            for (const QVariant &row : rows) {
                const QVariantMap map = row.toMap();
                result.append(QString(map.value(QStringLiteral("depth")).toInt(), u'>')
                              + map.value(QStringLiteral("name")).toString()
                              + (map.value(QStringLiteral("expanded")).toBool() ? QStringLiteral("/") : QString()));
            }
            return result;
        };
        // Fermé : dossiers d'abord, sans les fichiers cachés
        QCOMPARE(names(EditorIO::tree(dir.path(), {}, false)),
                 QStringList({ "docs", "src", "README.md" }));
        // Les dossiers ouverts, même imbriqués ; un dossier ouvert dans un
        // dossier fermé reste caché
        const QString src = dir.filePath(QStringLiteral("src"));
        const QString deep = dir.filePath(QStringLiteral("src/deep"));
        QCOMPARE(names(EditorIO::tree(dir.path(), { src, deep }, false)),
                 QStringList({ "docs", "src/", ">deep/", ">>b.cpp", ">a.cpp", "README.md" }));
        QCOMPARE(names(EditorIO::tree(dir.path(), { deep }, true)),
                 QStringList({ "docs", "src", ".hidden", "README.md" }));
        QVERIFY(EditorIO::tree(QString(), {}, false).isEmpty());
    }
};

QTEST_MAIN(TestEditor)
#include "tst_editor.moc"
