#include "intents.h"
#include "outputview.h"
#include "ptysession.h"
#include "terminalwindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSpinBox>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>

namespace {
bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
}

class TerminalTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void gridKeysPasteAndBell();
    void searchScrollbackAndOpenLink();
    void rejoinsCutLines();
    void respectsShellAndPersistsBashHistory();
    void tabsZoomAndProcessConfirmation();
    void savesSettings();
    void proposesCommands();

private:
    QTemporaryDir m_home;
};

void TerminalTest::initTestCase()
{
    QVERIFY(m_home.isValid());
    qputenv("HOME", QFile::encodeName(m_home.path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_home.filePath(QStringLiteral("config"))));
    QCoreApplication::setOrganizationName(QStringLiteral("NashiTerminalTest"));
    QCoreApplication::setApplicationName(QStringLiteral("NashiTerminalTest"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_home.path());
    QVERIFY(writeFile(m_home.filePath(QStringLiteral(".bashrc")),
        "HISTFILE=$HOME/.bash_history\nPS1='NASHI> '\nPROMPT_COMMAND='printf %s hook-marker'\n"));
}

void TerminalTest::gridKeysPasteAndBell()
{
    OutputView view;
    QSignalSpy input(&view, &OutputView::input);
    QSignalSpy bell(&view, &OutputView::bell);
    QSignalSpy screen(&view, &OutputView::alternateScreenChanged);

    QTest::keyClick(&view, Qt::Key_Tab);
    QTest::keyClick(&view, Qt::Key_R, Qt::ControlModifier);
    QTest::keyClick(&view, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("\t"));
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("\x12"));
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("\x04"));

    view.feed("\a\x1b[?1049h\x1b[?1h\x1b[?2004h");
    QCOMPARE(bell.size(), 1);
    QCOMPARE(screen.size(), 1);
    QVERIFY(view.alternateScreen());
    QTest::keyClick(&view, Qt::Key_Up);
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("\x1bOA"));

    QApplication::clipboard()->setText(QStringLiteral("test\x1b[0m\nligne"));
    QTest::keyClick(&view, Qt::Key_V, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("\x1b[200~"));
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("test[0m\rligne"));
    QCOMPARE(input.takeFirst().at(0).toByteArray(), QByteArray("\x1b[201~"));

    view.feed("\x1b[?1049l");
    QCOMPARE(screen.size(), 2);
    QVERIFY(!view.alternateScreen());
}

void TerminalTest::searchScrollbackAndOpenLink()
{
    OutputView view;
    view.resize(440, 180);
    view.show();
    QCoreApplication::processEvents();
    view.feed("premier R\xc3\xa9sultat\r\n");
    for (int line = 0; line < 20; ++line)
        view.feed("une ligne\r\n");
    view.feed("dernier r\xc3\xa9sultat\r\n");
    QVERIFY(view.verticalScrollBar()->maximum() > 0);
    QVERIFY(view.findText(QStringLiteral("résultat"), true, true));
    QCOMPARE(view.verticalScrollBar()->value(), view.verticalScrollBar()->maximum());
    QVERIFY(view.findText(QStringLiteral("résultat"), true));
    QCOMPARE(view.verticalScrollBar()->value(), 0);
    QVERIFY(view.findText(QStringLiteral("résultat"), true));
    QCOMPARE(view.verticalScrollBar()->value(), view.verticalScrollBar()->maximum());
    QVERIFY(!view.findText(QStringLiteral("absent"), false, true));
    view.setHistoryLimit(0);
    QCOMPARE(view.verticalScrollBar()->maximum(), 0);

    OutputView links;
    links.resize(440, 180);
    links.show();
    QCoreApplication::processEvents();
    links.feed("https://example.org/p?q=1.\r\nfile:///tmp/test\r\n");
    QSignalSpy opened(&links, &OutputView::linkActivated);
    const int rowHeight = links.fontMetrics().height() + 2;
    QTest::mouseClick(links.viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(20, 8));
    QTest::mouseClick(links.viewport(), Qt::LeftButton, Qt::ControlModifier, QPoint(20, 8 + rowHeight));
    QVERIFY(opened.isEmpty());
    QTest::mouseClick(links.viewport(), Qt::LeftButton, Qt::ControlModifier, QPoint(20, 8));
    QCOMPARE(opened.size(), 1);
    QCOMPARE(opened.first().first().toUrl(), QUrl(QStringLiteral("https://example.org/p?q=1")));

    const QPoint start(4, 8);
    const QPoint end(4 + 4 * links.fontMetrics().horizontalAdvance(QLatin1Char('M')), 8);
    QTest::mousePress(links.viewport(), Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(links.viewport(), end);
    QTest::mouseRelease(links.viewport(), Qt::LeftButton, Qt::NoModifier, end);
    QTest::keyClick(&links, Qt::Key_C, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("https"));

    QSignalSpy menu(&links, &OutputView::contextMenuRequested);
    QTest::mouseClick(links.viewport(), Qt::RightButton, Qt::NoModifier, start);
    QCOMPARE(menu.size(), 1);
    QVERIFY(links.hasSelection());
    links.selectAll();
    links.copySelection();
    QVERIFY(QApplication::clipboard()->text().contains(QStringLiteral("https")));
    QVERIFY(!QApplication::clipboard()->text().endsWith(QLatin1Char('\n')));

    const QString wrapped = QStringLiteral("https://example.org/") + QString(links.gridSize().width(), QLatin1Char('a'));
    links.feed(wrapped.toUtf8());
    QTest::mouseClick(links.viewport(), Qt::LeftButton, Qt::ControlModifier, QPoint(20, 8 + 3 * rowHeight));
    QCOMPARE(opened.size(), 2);
    QCOMPARE(opened.last().first().toUrl(), QUrl(wrapped));
}

void TerminalTest::rejoinsCutLines()
{
    const auto text = [](OutputView &view) {
        view.selectAll();
        view.copySelection();
        return QApplication::clipboard()->text().split(u'\n');
    };
    // Le texte tel qu'on le verrait à cette largeur, caractères larges de deux colonnes.
    const auto wrap = [](const QStringList &lines, int columns) {
        QStringList rows;
        for (const QString &line : lines) {
            QString row;
            int used = 0;
            for (const QChar character : line) {
                const int width = character.unicode() > 0x3000 ? 2 : 1;
                if (used + width > columns) {
                    rows << row;
                    row.clear();
                    used = 0;
                }
                row += character;
                used += width;
            }
            rows << row;
        }
        return rows;
    };

    OutputView view;
    view.resize(440, 180);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    QStringList lines;
    for (int i = 0; i < 40; ++i) {
        // Des longueurs variées, dont pile la largeur, pour couper partout.
        const int length = i % 5 == 0 ? view.gridSize().width() : (i * 37) % 190;
        QString line = QStringLiteral("%1:").arg(i);
        while (line.size() < length)
            line += QChar(char16_t(u'a' + line.size() % 26));
        lines << line;
    }
    lines << QStringLiteral("fin");
    view.feed(lines.join(QStringLiteral("\r\n")).toUtf8());
    QCOMPARE(text(view), wrap(lines, view.gridSize().width()));

    // Largeur et hauteur changent, dans les deux sens : rien ne se perd.
    for (const QSize size : {QSize(700, 180), QSize(300, 180), QSize(300, 90), QSize(900, 400),
                             QSize(180, 60), QSize(1500, 120), QSize(440, 700), QSize(440, 180)}) {
        view.resize(size);
        QCOMPARE(text(view), wrap(lines, view.gridSize().width()));
    }
    // Le curseur a suivi : la suite s'écrit au bon endroit.
    view.feed(" !");
    lines.last() += QStringLiteral(" !");
    QCOMPARE(text(view), wrap(lines, view.gridSize().width()));

    // Sous une ligne qui remplit pile la largeur, le curseur reste en dessous.
    OutputView full;
    full.resize(440, 180);
    full.show();
    QVERIFY(QTest::qWaitForWindowExposed(&full));
    const QString exact(full.gridSize().width(), u'a');
    full.feed((exact + QStringLiteral("\r\n")).toUtf8());
    full.resize(440, 60);
    full.feed("suite");
    QCOMPARE(text(full), QStringList({exact, QStringLiteral("suite")}));

    // Un programme plein écran ouvert et refermé ne casse pas les liens.
    view.feed("\x1b[?1049hplein \xc3\xa9" "cran\x1b[?1049l");
    view.resize(800, 180);
    QCOMPARE(text(view), wrap(lines, view.gridSize().width()));

    // Un écran effacé n'est plus la suite de ce qui précède.
    OutputView cleared;
    cleared.resize(440, 180);
    cleared.show();
    QVERIFY(QTest::qWaitForWindowExposed(&cleared));
    const int columns = cleared.gridSize().width();
    const int rows = cleared.gridSize().height();
    cleared.feed(QByteArray(columns, 'a') + "FIN" + QByteArray("\r\nx").repeated(rows - 1));
    cleared.feed("\x1b[H\x1b[2Jinvite");
    cleared.resize(900, 180);
    QCOMPARE(text(cleared).value(0), QString(columns, u'a'));
    QVERIFY(text(cleared).contains(QStringLiteral("invite")));

    // Agrandir derrière un programme plein écran n'invente rien.
    OutputView behind;
    behind.resize(440, 180);
    behind.show();
    QVERIFY(QTest::qWaitForWindowExposed(&behind));
    behind.feed(QByteArray(columns, 'a') + "FIN" + QByteArray("\r\nx").repeated(rows - 1) + "\x1b[?1049h");
    behind.resize(700, 180);
    behind.resize(900, 180);
    behind.feed("\x1b[?1049l");
    QStringList expected {QString(columns, u'a'), QStringLiteral("FIN")};
    for (int i = 1; i < rows; ++i)
        expected << QStringLiteral("x");
    QCOMPARE(text(behind), expected);

    // Le japonais aussi : aucun caractère perdu ni ajouté.
    OutputView japanese;
    japanese.resize(440, 180);
    japanese.show();
    QVERIFY(QTest::qWaitForWindowExposed(&japanese));
    const QString long1 = QStringLiteral("日本語の長い行").repeated(12);
    japanese.feed((long1 + QStringLiteral("\r\nx").repeated(12)).toUtf8());
    for (const int width : {301, 517, 260, 443})
        japanese.resize(width, 180);
    japanese.resize(2000, 180);
    QCOMPARE(text(japanese).first().remove(u' '), long1);

    // Un historique plein reste rapide à recouper.
    OutputView big;
    big.resize(900, 400);
    big.show();
    QVERIFY(QTest::qWaitForWindowExposed(&big));
    big.feed((QByteArray(150, 'z') + "\r\n").repeated(6000));
    QElapsedTimer timer;
    timer.start();
    big.resize(700, 400);
    qInfo("historique plein recoupé en %lld ms", timer.elapsed());
}

void TerminalTest::respectsShellAndPersistsBashHistory()
{
    const QString alternate = m_home.filePath(QStringLiteral("test-shell"));
    QVERIFY(writeFile(alternate, "#!/bin/sh\nprintf 'shell:%s args:%s\\n' \"$SHELL\" \"$1\"\n"));
    QVERIFY(QFile::setPermissions(alternate, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    qputenv("SHELL", QFile::encodeName(alternate));
    PtySession custom;
    QByteArray output;
    connect(&custom, &PtySession::data, this, [&](const QByteArray &bytes) { output += bytes; });
    QVERIFY(custom.start(m_home.path()));
    QTRY_VERIFY(output.contains("shell:" + QFile::encodeName(alternate) + " args:-i"));
    QTRY_VERIFY(!custom.running());

    const QString bash = QStandardPaths::findExecutable(QStringLiteral("bash"));
    if (bash.isEmpty())
        QSKIP("Bash est requis pour tester son historique.");
    qputenv("SHELL", QFile::encodeName(bash));

    const QString history = m_home.filePath(QStringLiteral(".bash_history"));
    PtySession first;
    QByteArray firstOutput;
    connect(&first, &PtySession::data, this, [&](const QByteArray &bytes) { firstOutput += bytes; });
    QVERIFY(first.start(m_home.path()));
    QTRY_VERIFY(firstOutput.contains("hook-marker") && firstOutput.contains("NASHI> "));
    first.write("echo nashi-history-one\r");
    QTRY_VERIFY(readFile(history).contains("echo nashi-history-one\n"));

    PtySession second;
    QByteArray secondOutput;
    connect(&second, &PtySession::data, this, [&](const QByteArray &bytes) { secondOutput += bytes; });
    QVERIFY(second.start(m_home.path()));
    QTRY_VERIFY(secondOutput.contains("NASHI> "));
    second.write("\x1b[A");
    QTRY_VERIFY(secondOutput.contains("echo nashi-history-one"));
    second.write("\x03");
    QTRY_VERIFY(secondOutput.count("NASHI> ") > 1);
    second.write("echo nashi-history-two\r");
    QTRY_VERIFY(readFile(history).contains("echo nashi-history-two\n"));
    QVERIFY(readFile(history).contains("echo nashi-history-one\n"));
    first.write("\x04");
    second.write("\x04");
    QTRY_VERIFY(!first.running() && !second.running());
}

void TerminalTest::tabsZoomAndProcessConfirmation()
{
    const QString bash = QStandardPaths::findExecutable(QStringLiteral("bash"));
    if (bash.isEmpty())
        QSKIP("Bash est requis pour tester le contrôle des tâches.");
    qputenv("SHELL", QFile::encodeName(bash));

    TerminalWindow window(m_home.path(), {});
    window.show();
    window.activateWindow();
    auto *tabs = window.findChild<QTabBar *>(QStringLiteral("terminalTabs"));
    QVERIFY(tabs);
    auto *view = window.findChild<OutputView *>();
    QVERIFY(view);
    auto *session = window.findChild<PtySession *>();
    QVERIFY(session);
    QByteArray firstOutput;
    connect(session, &PtySession::data, this, [&](const QByteArray &bytes) { firstOutput += bytes; });
    QTRY_VERIFY(firstOutput.contains("NASHI> "));
    QTRY_VERIFY(window.isActiveWindow());
    const int initialSize = view->font().pixelSize();
    QTest::keyClick(view, Qt::Key_Equal, Qt::ControlModifier);
    QCOMPARE(view->font().pixelSize(), initialSize + 1);
    QTest::keyClick(view, Qt::Key_0, Qt::ControlModifier);
    QCOMPARE(view->font().pixelSize(), initialSize);

    auto *search = window.findChild<QLineEdit *>(QStringLiteral("terminalSearch"));
    QVERIFY(search);
    QTest::keyClick(view, Qt::Key_F, Qt::ControlModifier | Qt::ShiftModifier);
    QTRY_VERIFY(search->hasFocus());
    search->setText(QStringLiteral("hook-marker"));
    QTest::keyClick(search, Qt::Key_Escape);
    QVERIFY(!search->isVisible());

    QTest::keyClick(view, Qt::Key_T, Qt::ControlModifier | Qt::ShiftModifier);
    QTRY_COMPARE(tabs->count(), 2);
    QCOMPARE(tabs->currentIndex(), 1);
    view->feed("\a\a");
    QVERIFY(tabs->tabText(0).endsWith(QStringLiteral(" •")));
    QTest::keyClick(window.focusWidget(), Qt::Key_PageUp, Qt::ControlModifier);
    QCOMPARE(tabs->currentIndex(), 0);
    QVERIFY(!tabs->tabText(0).endsWith(QStringLiteral(" •")));

    session->write("sleep 30 &\r");
    QTRY_VERIFY(session->hasJobs() && !session->busy());
    bool cancelled = false;
    QTimer dialogTimer;
    dialogTimer.setInterval(10);
    const auto cancel = connect(&dialogTimer, &QTimer::timeout, this, [&] {
        if (auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            cancelled = true;
            dialog->button(QMessageBox::Cancel)->click();
        }
    });
    dialogTimer.start();
    tabs->tabCloseRequested(0);
    dialogTimer.stop();
    disconnect(cancel);
    QVERIFY(cancelled);
    QCOMPARE(tabs->count(), 2);
    QVERIFY(session->hasJobs());

    bool confirmed = false;
    connect(&dialogTimer, &QTimer::timeout, this, [&] {
        if (auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            for (auto *button : dialog->buttons()) {
                if (dialog->buttonRole(button) == QMessageBox::DestructiveRole) {
                    confirmed = true;
                    button->click();
                    break;
                }
            }
        }
    });
    dialogTimer.start();
    tabs->tabCloseRequested(0);
    dialogTimer.stop();
    QVERIFY(confirmed);
    QCOMPARE(tabs->count(), 1);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    auto *remaining = window.findChild<PtySession *>();
    QVERIFY(remaining);
    remaining->write("sleep 30\r");
    QTRY_VERIFY(remaining->busy());
    auto *menu = window.findChild<QToolButton *>(QStringLiteral("terminalMenu"));
    QVERIFY(menu);
    menu->click();
    QPushButton *stop = nullptr;
    for (auto *button : window.findChildren<QPushButton *>(QStringLiteral("menuItem"))) {
        if (button->text() == QStringLiteral("arrête le processus…"))
            stop = button;
    }
    QVERIFY(stop && stop->isEnabled());
    confirmed = false;
    dialogTimer.start();
    stop->click();
    dialogTimer.stop();
    QVERIFY(confirmed);
    QTRY_VERIFY(!remaining->busy());
    QCOMPARE(tabs->count(), 1);
    QVERIFY(window.close());
}

void TerminalTest::savesSettings()
{
    const QString bash = QStandardPaths::findExecutable(QStringLiteral("bash"));
    if (bash.isEmpty())
        QSKIP("Bash est requis pour ouvrir le terminal de test.");
    qputenv("SHELL", QFile::encodeName(bash));

    TerminalWindow window(m_home.path(), {});
    window.show();
    auto *menu = window.findChild<QToolButton *>(QStringLiteral("terminalMenu"));
    QVERIFY(menu);
    menu->click();
    QPushButton *settings = nullptr;
    for (auto *button : window.findChildren<QPushButton *>(QStringLiteral("menuItem"))) {
        if (button->text() == QStringLiteral("réglages…"))
            settings = button;
    }
    QVERIFY(settings);
    bool rejectedInvalidPath = false;
    QTimer::singleShot(0, &window, [&] {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dialog)
            return;
        auto *path = dialog->findChild<QLineEdit *>(QStringLiteral("shellPath"));
        auto *buttons = dialog->findChild<QDialogButtonBox *>();
        const auto spinBoxes = dialog->findChildren<QSpinBox *>();
        const auto checkBoxes = dialog->findChildren<QCheckBox *>();
        if (!path || !buttons || spinBoxes.size() != 3 || checkBoxes.size() != 4) {
            dialog->reject();
            return;
        }
        path->setText(QStringLiteral("un-shell-inexistant"));
        buttons->button(QDialogButtonBox::Save)->click();
        rejectedInvalidPath = dialog->isVisible();
        path->setText(bash);
        spinBoxes[0]->setValue(19);
        spinBoxes[2]->setValue(1234);
        checkBoxes[3]->setChecked(false);
        buttons->button(QDialogButtonBox::Save)->click();
    });
    settings->click();
    QVERIFY(rejectedInvalidPath);
    QCOMPARE(window.findChild<OutputView *>()->font().pixelSize(), 19);
    const QSettings stored;
    QCOMPARE(stored.value(QStringLiteral("shell")).toString(), bash);
    QCOMPARE(stored.value(QStringLiteral("fontSize")).toInt(), 19);
    QCOMPARE(stored.value(QStringLiteral("scrollbackLines")).toInt(), 1234);
    QVERIFY(!stored.value(QStringLiteral("bellNotifications")).toBool());
    QVERIFY(window.close());
}

void TerminalTest::proposesCommands()
{
    QCOMPARE(proposeCommand(QStringLiteral("Combien de place reste-t-il ?")), QStringLiteral("df -h"));
    QCOMPARE(proposeCommand(QStringLiteral("mets à jour le système")), QStringLiteral("sudo pacman -Syu"));
    QCOMPARE(proposeCommand(QStringLiteral("quelle mémoire reste")), QStringLiteral("free -h"));
    QCOMPARE(proposeCommand(QStringLiteral("ls -a")), QStringLiteral("ls -a"));
    QVERIFY(proposeCommand(QStringLiteral("fais-moi un café")).isEmpty());
    QVERIFY(proposeCommand(QStringLiteral("   ")).isEmpty());
}

QTEST_MAIN(TerminalTest)
#include "tst_terminal.moc"
