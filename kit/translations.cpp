#include "translations.h"

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

using namespace Qt::StringLiterals;

namespace {

// Catalogue de la langue du système, sinon l'anglais hors français.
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

}

void Nashi::loadTranslations(QCoreApplication &app, const QString &catalog)
{
    // Qt : boutons et menus standard. Pas de repli anglais, c'est sa
    // langue source.
    auto *qt = new QTranslator(&app);
    if (qt->load(QLocale(), u"qtbase"_s, u"_"_s, QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(qt);
    else
        delete qt;

    load(app, u"nashi-kit"_s, u":/i18n"_s);
    load(app, catalog, u":/i18n"_s);
}

void Nashi::reloadTranslations(QCoreApplication &app, const QString &catalog)
{
    // loadTranslations() donne l'application pour parent à ses traducteurs
    const auto translators = app.findChildren<QTranslator *>(Qt::FindDirectChildrenOnly);
    for (QTranslator *translator : translators) {
        QCoreApplication::removeTranslator(translator);
        delete translator;
    }
    loadTranslations(app, catalog);
}
