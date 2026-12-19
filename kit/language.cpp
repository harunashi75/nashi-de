#include "language.h"

#include <QDir>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace {

const auto Key = u"language"_s;

QSettings settings()
{
    return QSettings(u"Nashi"_s, u"NashiDesktop"_s);
}

}

QString Nashi::interfaceLanguage()
{
    const QString code = settings().value(Key).toString();
    // Un catalogue retiré depuis : on revient à la langue du système
    return interfaceLanguages().contains(code) ? code : QString();
}

bool Nashi::writeInterfaceLanguage(const QString &code)
{
    if (!code.isEmpty() && !interfaceLanguages().contains(code))
        return false;
    QSettings file = settings();
    if (code.isEmpty())
        file.remove(Key);
    else
        file.setValue(Key, code);
    file.sync();
    return file.status() == QSettings::NoError;
}

QStringList Nashi::interfaceLanguages()
{
    // Le catalogue du kit existe pour chaque langue traduite
    QStringList codes { u"fr"_s };
    const auto files = QDir(u":/i18n"_s).entryList({ u"nashi-kit_*.qm"_s }, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const QString code = file.section(u'_', 1).section(u'.', 0, 0);
        if (!code.isEmpty() && !codes.contains(code))
            codes.append(code);
    }
    return codes;
}

QLocale Nashi::interfaceLocale(const QString &code)
{
    const QLocale system = QLocale::system();
    if (code.isEmpty())
        return system;
    const QLocale chosen(code);
    if (chosen.language() == system.language())
        return system;
    return QLocale(chosen.language(), system.territory());
}

Nashi::LanguageNotifier *Nashi::LanguageNotifier::instance()
{
    static LanguageNotifier notifier;
    return &notifier;
}
