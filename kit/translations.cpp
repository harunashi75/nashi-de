#include "translations.h"

#include "language.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlEngine>
#include <QQuickView>
#include <QSet>
#include <QTranslator>
#include <QWindow>

using namespace Qt::StringLiterals;

namespace {

// Catalogue de la langue par défaut, sinon l'anglais hors français.
// Le français est la langue source : son catalogue ne porte que les
// pluriels, et l'absence de catalogue n'empêche rien.
void load(QCoreApplication &app, const QString &name, const QString &dir)
{
    auto *translator = new QTranslator(&app);
    const QLocale locale;
    if (translator->load(locale, name, u"_"_s, dir)
        || (locale.language() != QLocale::French && translator->load(name + u"_en"_s, dir))) {
        app.installTranslator(translator);
        return;
    }
    delete translator;
}

// Qt (boutons et menus standard), NashiKit, puis le catalogue de l'application
void install(QCoreApplication &app, const QString &catalog)
{
    // Pas de repli anglais pour Qt : c'est sa langue source
    auto *qt = new QTranslator(&app);
    if (qt->load(QLocale(), u"qtbase"_s, u"_"_s, QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(qt);
    else
        delete qt;

    load(app, u"nashi-kit"_s, u":/i18n"_s);
    load(app, catalog, u":/i18n"_s);
}

// Suit la langue choisie dans Réglages : Nashi Core l'annonce sur le bus
class Follower : public QObject
{
    Q_OBJECT

public:
    Follower(QCoreApplication &app, const QString &catalog, const QString &language)
        : QObject(&app), m_catalog(catalog), m_language(language)
    {
        QDBusConnection::sessionBus().connect(u"org.nashi.Core"_s, u"/org/nashi/Core"_s,
            u"org.nashi.Core"_s, u"LanguageChanged"_s, this, SLOT(change(QString)));
    }

public slots:
    void change(const QString &language)
    {
        // Le bureau reçoit aussi sa propre annonce
        if (language == m_language)
            return;
        m_language = language;
        QLocale::setDefault(Nashi::interfaceLocale(language));
        Nashi::reloadTranslations(*QCoreApplication::instance(), m_catalog);
        Nashi::retranslate();
        emit Nashi::LanguageNotifier::instance()->changed();
    }

private:
    QString m_catalog;
    QString m_language;
};

}

void Nashi::loadTranslations(QCoreApplication &app, const QString &catalog)
{
    const QString language = interfaceLanguage();
    if (!language.isEmpty())
        QLocale::setDefault(interfaceLocale(language));
    install(app, catalog);
    // Une seule fois par application, et seulement si elle a une session
    if (!app.findChild<Follower *>(QString(), Qt::FindDirectChildrenOnly)
        && QDBusConnection::sessionBus().isConnected())
        new Follower(app, catalog, language);
}

void Nashi::reloadTranslations(QCoreApplication &app, const QString &catalog)
{
    // install() donne l'application pour parent à ses traducteurs
    const auto translators = app.findChildren<QTranslator *>(Qt::FindDirectChildrenOnly);
    for (QTranslator *translator : translators) {
        QCoreApplication::removeTranslator(translator);
        delete translator;
    }
    install(app, catalog);
}

void Nashi::ignoreLanguageChanges(QCoreApplication &app)
{
    delete app.findChild<Follower *>(QString(), Qt::FindDirectChildrenOnly);
}

void Nashi::retranslate()
{
    // Chaque fenêtre QML connaît son moteur ; une fenêtre sans moteur
    // (QWidget, boîte de dialogue native) se retraduit par l'événement
    // LanguageChange que Qt lui envoie déjà
    QSet<QQmlEngine *> engines;
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        QQmlEngine *engine = qmlEngine(window);
        if (auto *view = qobject_cast<QQuickView *>(window))
            engine = view->engine();
        if (engine)
            engines.insert(engine);
    }
    for (QQmlEngine *engine : std::as_const(engines))
        engine->retranslate();
}

bool Nashi::setLanguage(const QString &code)
{
    const QString core = u"org.nashi.Core"_s;
    auto message = QDBusMessage::createMethodCall(core, u"/org/nashi/Core"_s, core, u"SetLanguage"_s);
    message << code;
    const QDBusReply<bool> reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
    if (reply.isValid())
        return reply.value();

    // Pas de Nashi Core : cette application seule
    if (!writeInterfaceLanguage(code))
        return false;
    if (auto *follower = QCoreApplication::instance()->findChild<Follower *>(QString(), Qt::FindDirectChildrenOnly))
        follower->change(code);
    return true;
}

#include "translations.moc"
