#include "fileactions.h"
#include "fileconflicts.h"

#include <QDialog>

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QMimeData>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <unistd.h>

namespace {
QUrl fileUrl(const QDir &root, const QString &path)
{
    return QUrl::fromLocalFile(root.filePath(path));
}

bool writeFile(const QUrl &url, const QByteArray &bytes)
{
    QFile file(url.toLocalFile());
    return file.open(QIODevice::WriteOnly | QIODevice::NewOnly) && file.write(bytes) == bytes.size();
}

QByteArray readFile(const QUrl &url)
{
    QFile file(url.toLocalFile());
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// Les questions de KIO ne doivent plus ouvrir de fenêtre KDE.
bool kdeDialogVisible()
{
    const auto widgets = QApplication::topLevelWidgets();
    return std::any_of(widgets.cbegin(), widgets.cend(), [](QWidget *widget) {
        return qobject_cast<QDialog *>(widget) && widget->isVisible();
    });
}
}

class FileActionsTest : public QObject
{
    Q_OBJECT

public:
    explicit FileActionsTest(const QString &profile) : m_profile(profile) {}

private slots:
    void copyThroughClipboardAndUndo()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir root(temp.path());
        QVERIFY(root.mkdir("destination"));
        const auto source = fileUrl(root, "original.txt");
        const auto destination = fileUrl(root, "destination/original.txt");
        QVERIFY(writeFile(source, "original"));
        QSignalSpy errors(&m_actions, &FileActions::failed);

        m_actions.copyToClipboard({source}, false);
        m_actions.paste(fileUrl(root, "destination"));
        QTRY_VERIFY(!m_actions.busy());
        QCOMPARE(readFile(source), "original");
        QCOMPARE(readFile(destination), "original");
        QVERIFY(m_actions.canUndo());
        m_actions.undo();
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(!QFile::exists(destination.toLocalFile()));
        QCOMPARE(readFile(source), "original");
        QVERIFY(errors.isEmpty());
    }

    void cutAndUndoMove()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir root(temp.path());
        QVERIFY(root.mkdir("destination"));
        const auto source = fileUrl(root, "move.txt");
        const auto destination = fileUrl(root, "destination/move.txt");
        QVERIFY(writeFile(source, "move"));
        QSignalSpy errors(&m_actions, &FileActions::failed);

        m_actions.copyToClipboard({source}, true);
        m_actions.paste(fileUrl(root, "destination"));
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(!QFile::exists(source.toLocalFile()));
        QCOMPARE(readFile(destination), "move");
        QVERIFY(!m_actions.canPaste());
        QVERIFY(m_actions.canUndo());
        m_actions.undo();
        QTRY_VERIFY(!m_actions.busy());
        QCOMPARE(readFile(source), "move");
        QVERIFY(!QFile::exists(destination.toLocalFile()));
        QVERIFY(errors.isEmpty());
    }

    void createAndRename()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir root(temp.path());
        const auto folder = QUrl::fromLocalFile(temp.path());
        const auto first = fileUrl(root, "a # %.txt");
        const auto renamed = fileUrl(root, "b # %.txt");
        QSignalSpy errors(&m_actions, &FileActions::failed);

        m_actions.createFile(folder, first.fileName());
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(QFile::exists(first.toLocalFile()));
        {
            QFile file(first.toLocalFile());
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write("keep"), 4);
        }
        m_actions.createFile(folder, first.fileName());
        QTRY_VERIFY(!m_actions.busy());
        QCOMPARE(errors.count(), 1);
        QCOMPARE(readFile(first), "keep");

        m_actions.rename(first, renamed.fileName());
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(!QFile::exists(first.toLocalFile()));
        QCOMPARE(readFile(renamed), "keep");
        QVERIFY(m_actions.canUndo());
        m_actions.undo();
        QTRY_VERIFY(!m_actions.busy());
        QCOMPARE(readFile(first), "keep");
        QCOMPARE(errors.count(), 1);
    }

    void trashUndoAndPermanentDelete()
    {
        QTemporaryDir temp(QDir(m_profile).filePath("trash-case-XXXXXX"));
        QVERIFY(temp.isValid());
        const auto source = fileUrl(QDir(temp.path()), "trash.txt");
        QVERIFY(writeFile(source, "recoverable"));
        QSignalSpy errors(&m_actions, &FileActions::failed);
        QSignalSpy changed(&m_actions, &FileActions::trashChanged);

        m_actions.trash({source});
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY2(errors.isEmpty(), qPrintable(errors.isEmpty() ? QString() : errors.first().first().toString()));
        QCOMPARE(changed.count(), 1);
        QVERIFY(!QFile::exists(source.toLocalFile()));
        QVERIFY(m_actions.canUndo());
        m_actions.undo();
        QTRY_VERIFY(!m_actions.busy());
        QCOMPARE(changed.count(), 2);
        QCOMPARE(readFile(source), "recoverable");
        const bool canUndo = m_actions.canUndo();
        m_actions.deletePermanently({source});
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(!QFile::exists(source.toLocalFile()));
        QCOMPARE(m_actions.canUndo(), canUndo);
        QVERIFY(errors.isEmpty());
    }

    void conflicts_data()
    {
        QTest::addColumn<QString>("choice");
        QTest::newRow("skip-all") << QStringLiteral("skip");
        QTest::newRow("rename-all") << QStringLiteral("rename");
        QTest::newRow("replace-all") << QStringLiteral("overwrite");
    }

    void conflicts()
    {
        QFETCH(QString, choice);
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir root(temp.path());
        QVERIFY(root.mkdir("destination"));
        QList<QUrl> sources;
        for (const auto &name : {QStringLiteral("a.txt"), QStringLiteral("b.txt")}) {
            const auto source = fileUrl(root, name);
            QVERIFY(writeFile(source, "incoming"));
            QVERIFY(writeFile(fileUrl(root, "destination/" + name), "existing"));
            sources.append(source);
        }
        const bool skip = choice == QLatin1String("skip");
        const bool overwrite = choice == QLatin1String("overwrite");
        m_actions.copyToClipboard(sources, skip);
        m_actions.paste(fileUrl(root, "destination"));
        auto *conflicts = m_actions.conflicts();
        QTRY_VERIFY(!conflicts->current().isEmpty());
        const auto question = conflicts->current();
        QCOMPARE(question.value("kind").toString(), QStringLiteral("rename"));
        QCOMPARE(question.value("name").toString(), QStringLiteral("a.txt"));
        QVERIFY(question.value("multiple").toBool());
        QVERIFY(question.value("canOverwrite").toBool());
        QVERIFY(!kdeDialogVisible());
        conflicts->resolve(choice, true);
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(conflicts->current().isEmpty());
        QVERIFY(!kdeDialogVisible());
        const QDir directory(root.filePath("destination"));
        QCOMPARE(directory.entryList(QDir::Files).size(), skip || overwrite ? 2 : 4);
        QCOMPARE(readFile(fileUrl(directory, "a.txt")), overwrite ? "incoming" : "existing");
        QCOMPARE(readFile(fileUrl(directory, "b.txt")), overwrite ? "incoming" : "existing");
        if (skip)
            QCOMPARE(QApplication::clipboard()->mimeData()->urls(), sources);
        if (overwrite)
            QVERIFY(!m_actions.canUndo());
        if (!skip && !overwrite) {
            QVERIFY(m_actions.canUndo());
            m_actions.undo();
            QTRY_VERIFY(!m_actions.busy());
            QCOMPARE(directory.entryList(QDir::Files).size(), 2);
        }
    }

    void renameConflictWithChosenName()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir root(temp.path());
        QVERIFY(root.mkdir("destination"));
        const auto source = fileUrl(root, "note.txt");
        QVERIFY(writeFile(source, "incoming"));
        QVERIFY(writeFile(fileUrl(root, "destination/note.txt"), "existing"));
        m_actions.copyToClipboard({source}, false);
        m_actions.paste(fileUrl(root, "destination"));
        auto *conflicts = m_actions.conflicts();
        QTRY_VERIFY(!conflicts->current().isEmpty());
        QVERIFY(!conflicts->current().value("multiple").toBool());
        QVERIFY(!conflicts->current().value("suggestedName").toString().isEmpty());
        // Un nom avec « / » est refusé et la question reste posée.
        conflicts->resolve("rename", false, "a/b.txt");
        QVERIFY(!conflicts->current().isEmpty());
        conflicts->resolve("rename", false, "note (copie).txt");
        QTRY_VERIFY(!m_actions.busy());
        QCOMPARE(readFile(fileUrl(root, "destination/note.txt")), "existing");
        QCOMPARE(readFile(fileUrl(root, "destination/note (copie).txt")), "incoming");
        QVERIFY(!kdeDialogVisible());
    }

    void unreadableItemCanBeSkipped()
    {
        if (::geteuid() == 0)
            QSKIP("root peut lire tous les fichiers");
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir root(temp.path());
        QVERIFY(root.mkdir("destination"));
        const auto locked = fileUrl(root, "locked.txt");
        const auto open = fileUrl(root, "open.txt");
        QVERIFY(writeFile(locked, "secret"));
        QVERIFY(writeFile(open, "open"));
        QVERIFY(QFile::setPermissions(locked.toLocalFile(), QFileDevice::WriteOwner));
        m_actions.copyToClipboard({locked, open}, false);
        m_actions.paste(fileUrl(root, "destination"));
        auto *conflicts = m_actions.conflicts();
        QTRY_VERIFY(!conflicts->current().isEmpty());
        QCOMPARE(conflicts->current().value("kind").toString(), QStringLiteral("skip"));
        QVERIFY(!conflicts->current().value("message").toString().isEmpty());
        QVERIFY(!kdeDialogVisible());
        conflicts->resolve("skip", false);
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(!QFile::exists(fileUrl(root, "destination/locked.txt").toLocalFile()));
        QCOMPARE(readFile(fileUrl(root, "destination/open.txt")), "open");
    }

    void overlappingTransfersAreRejectedAndCancelIsPerJob()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir root(temp.path());
        QVERIFY(root.mkdir("one"));
        QVERIFY(root.mkdir("two"));
        const auto first = fileUrl(root, "first");
        const auto second = fileUrl(root, "second");
        const auto one = fileUrl(root, "one");
        const auto two = fileUrl(root, "two");
        QVERIFY(writeFile(first, "first"));
        QVERIFY(writeFile(second, "second"));
        QVERIFY(m_actions.drop({first}, one, Qt::CopyAction));
        QVERIFY(!m_actions.drop({second}, one, Qt::CopyAction));
        QVERIFY(m_actions.drop({second}, two, Qt::CopyAction));
        QCOMPARE(m_actions.transfers().size(), 2);
        m_actions.cancelTransfer(m_actions.transfers().first().toMap().value("id").toInt());
        QCOMPARE(m_actions.transfers().size(), 1);
        QTRY_VERIFY(!m_actions.busy());
        QVERIFY(!QFile::exists(fileUrl(root, "one/first").toLocalFile()));
        QCOMPARE(readFile(fileUrl(root, "two/second")), "second");
    }

    void rejectsCopyIntoOwnSubdirectoryThroughSymlink()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QDir root(temp.path());
        QVERIFY(root.mkpath("parent/child"));
        QVERIFY(QFile::link(root.filePath("parent/child"), root.filePath("alias")));
        QVERIFY(!m_actions.canDrop({fileUrl(root, "parent")}, fileUrl(root, "alias")));
        QSignalSpy errors(&m_actions, &FileActions::failed);
        m_actions.copyToClipboard({fileUrl(root, "parent")}, false);
        m_actions.paste(fileUrl(root, "alias"));
        QCOMPARE(errors.count(), 1);
        QVERIFY(!m_actions.busy());
    }

private:
    QString m_profile;
    FileActions m_actions;
};

int main(int argc, char **argv)
{
    QTemporaryDir profile(QDir::current().filePath(".nashi-files-test-XXXXXX"));
    QTemporaryDir runtime;
    if (!profile.isValid() || !runtime.isValid())
        return 1;
    // KIO ne met à la corbeille personnelle que ce qui est sur le disque de HOME
    qputenv("HOME", QFile::encodeName(profile.path()));
    qputenv("XDG_DATA_HOME", QFile::encodeName(profile.filePath("data")));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(profile.filePath("config")));
    qputenv("XDG_CACHE_HOME", QFile::encodeName(profile.filePath("cache")));
    qputenv("XDG_RUNTIME_DIR", QFile::encodeName(runtime.path()));
    QApplication app(argc, argv);
    FileActionsTest test(profile.path());
    return QTest::qExec(&test, argc, argv);
}

#include "tst_fileactions.moc"
