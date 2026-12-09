// Écran de verrouillage, chargé comme par KScreenLocker avec une fausse
// authentification : on doit toujours pouvoir saisir son mot de passe,
// même sans le module org.nashi.lock. Aucune action système n'est lancée.
// NASHI_GRAB_DIR=<dossier> enregistre des images de l'écran.

#include "services/activityfile.h"

#include <QDateTime>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class FakeAuthenticator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool unlocked MEMBER unlocked CONSTANT)
    Q_PROPERTY(QString infoMessage MEMBER infoMessage NOTIFY infoMessageChanged)
    Q_PROPERTY(QString errorMessage MEMBER errorMessage NOTIFY errorMessageChanged)

public:
    bool unlocked = false;
    QString infoMessage;
    QString errorMessage;
    QStringList responses;

    Q_INVOKABLE void startAuthenticating() {}
    Q_INVOKABLE void stopAuthenticating() {}
    Q_INVOKABLE void respond(const QString &response) { responses << response; }

signals:
    void failed(int kind);
    void succeeded();
    void infoMessageChanged();
    void errorMessageChanged();
};

class TestLockScreen : public QObject
{
    Q_OBJECT

    static void grab(QQuickView &view, const QString &name)
    {
        const QString dir = qEnvironmentVariable("NASHI_GRAB_DIR");
        if (!dir.isEmpty()) {
            QTest::qWait(400);
            view.grabWindow().save(dir + u'/' + name + u".png"_s);
        }
    }

private slots:
    void unlocks_data()
    {
        QTest::addColumn<bool>("withModule");
        QTest::newRow("avec le module") << true;
        QTest::newRow("sans le module") << false;
    }

    void unlocks()
    {
        QFETCH(bool, withModule);

        FakeAuthenticator authenticator;
        QQuickView view;
        if (withModule)
            view.engine()->addImportPath(QStringLiteral(NASHI_QML_DIR));
        view.rootContext()->setContextProperty(u"authenticator"_s, &authenticator);
        view.rootContext()->setContextProperty(u"kscreenlocker_userName"_s, u"Haru"_s);
        view.rootContext()->setContextProperty(u"kscreenlocker_userImage"_s, QString());
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(1366, 768);
        view.setSource(QUrl::fromLocalFile(QStringLiteral(NASHI_LOCK_DIR "/LockScreen.qml")));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        view.requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(&view));

        QQuickItem *root = view.rootObject();
        auto *password = root->findChild<QQuickItem *>(u"password"_s);
        auto *notice = root->findChild<QQuickItem *>(u"notice"_s);
        auto *access = root->findChild<QQuickItem *>(u"accessButton"_s);
        QVERIFY(password && notice && access);

        // Le champ est là d'emblée et a le clavier
        QVERIFY(password->isVisible());
        QVERIFY(password->hasActiveFocus());
        grab(view, u"lock-repos"_s);

        // Les icônes sont réellement dessinées, pas des cases vides
        QTRY_VERIFY([&] {
            const QImage screen = view.grabWindow();
            const QRect area = access->mapRectToScene(access->boundingRect()).toRect()
                                   .adjusted(8, 8, -8, -8);
            const QRgb background = screen.pixel(area.topLeft());
            for (int y = area.top(); y <= area.bottom(); ++y)
                for (int x = area.left(); x <= area.right(); ++x)
                    if (qAbs(qBlue(screen.pixel(x, y)) - qBlue(background)) > 60)
                        return true;
            return false;
        }());

        for (const char key : QByteArray("abc"))
            QTest::keyClick(&view, key);
        QCOMPARE(password->property("text").toString(), u"abc"_s);
        QTest::keyClick(&view, Qt::Key_Return);
        QCOMPARE(authenticator.responses, QStringList { u"abc"_s });

        // Refusé : champ vidé et message
        emit authenticator.failed(0);
        QCOMPARE(password->property("text").toString(), QString());
        QVERIFY(!notice->property("text").toString().isEmpty());
        grab(view, u"lock-refus"_s);

        // Échap efface la saisie ; taper depuis un bouton la reprend
        QTest::keyClick(&view, 'x');
        QTest::keyClick(&view, Qt::Key_Escape);
        QCOMPARE(password->property("text").toString(), QString());
        access->forceActiveFocus();
        QTest::keyClick(&view, 'z');
        QVERIFY(password->hasActiveFocus());
        QCOMPARE(password->property("text").toString(), u"z"_s);
        QTest::keyClick(&view, Qt::Key_Escape);

        for (const char key : QByteArray("juste"))
            QTest::keyClick(&view, key);
        QTest::keyClick(&view, Qt::Key_Return);
        QCOMPARE(authenticator.responses.last(), u"juste"_s);

        QSignalSpy quit(view.engine(), &QQmlEngine::quit);
        emit authenticator.succeeded();
        QCOMPARE(quit.size(), 1);
    }

    // « Pendant ton absence » : ce que le shell a noté depuis le verrouillage
    void tellsWhatHappenedWhileAway()
    {
        QTemporaryDir runtime;
        qputenv("XDG_RUNTIME_DIR", runtime.path().toUtf8());
        const QString journal = Nashi::Activity::defaultPath();
        QVERIFY(!journal.isEmpty());

        FakeAuthenticator authenticator;
        QQuickView view;
        view.engine()->addImportPath(QStringLiteral(NASHI_QML_DIR));
        view.rootContext()->setContextProperty(u"authenticator"_s, &authenticator);
        view.rootContext()->setContextProperty(u"kscreenlocker_userName"_s, u"Haru"_s);
        view.rootContext()->setContextProperty(u"kscreenlocker_userImage"_s, QString());
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(1366, 768);
        view.setSource(QUrl::fromLocalFile(QStringLiteral(NASHI_LOCK_DIR "/LockScreen.qml")));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowActive(&view));

        QQuickItem *root = view.rootObject();
        auto *absence = root->findChild<QQuickItem *>(u"absence"_s);
        QVERIFY(absence);
        // Rien de nouveau, et le verrouillage est tout frais : pas de ligne
        QVERIFY(!absence->isVisible());

        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        // Avant le verrouillage : ne compte pas
        Nashi::Activity::record(journal, u"notification"_s, u"Vieux"_s, now - 600000);
        Nashi::Activity::record(journal, u"notification"_s, u"Discord"_s, now + 10);
        Nashi::Activity::record(journal, u"notification"_s, u"Discord"_s, now + 20);
        Nashi::Activity::record(journal, u"download"_s, u"arch.iso"_s, now + 30);
        QVERIFY(QMetaObject::invokeMethod(root, "refreshActivity"));
        QVERIFY(absence->isVisible());
        QCOMPARE(absence->property("text").toString(),
                 u"Pendant ton absence : arch.iso est téléchargé, 2 notifications (Discord)."_s);
        grab(view, u"lock-absence"_s);
    }
};

QTEST_MAIN(TestLockScreen)
#include "tst_lockscreen.moc"
