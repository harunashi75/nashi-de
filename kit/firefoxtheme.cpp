#include "firefoxtheme.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace {

const QStringList Sheets { u"userChrome.css"_s, u"userContent.css"_s };
const QByteArray Mark = "/* Nashi :";
const QByteArray Preference = "toolkit.legacyUserProfileCustomizations.stylesheets";

QByteArray read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool write(const QString &path, const QByteArray &content)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size() && file.commit();
}

// Absente, ou posée par Nashi
bool ours(const QString &path)
{
    return !QFile::exists(path) || read(path).startsWith(Mark);
}

bool applyToProfile(const QString &profile, const QString &sourceDir)
{
    const QString chrome = profile + u"/chrome"_s;
    for (const QString &sheet : Sheets) {
        if (!ours(chrome + u'/' + sheet))
            return false;
    }
    bool changed = false;
    for (const QString &sheet : Sheets) {
        const QByteArray wanted = read(sourceDir + u'/' + sheet);
        const QString path = chrome + u'/' + sheet;
        if (wanted.isEmpty() || read(path) == wanted)
            continue;
        QDir().mkpath(chrome);
        changed = write(path, wanted) || changed;
    }
    // Firefox ne lit ces feuilles qu'avec cette préférence
    const QString prefs = profile + u"/user.js"_s;
    QByteArray content = read(prefs);
    if (!content.contains(Preference)) {
        if (!content.isEmpty() && !content.endsWith('\n'))
            content += '\n';
        content += "user_pref(\"" + Preference + "\", true);\n";
        changed = write(prefs, content) || changed;
    }
    return changed;
}

}

bool NashiFirefoxTheme::apply(const QString &firefoxDir, const QString &sourceDir)
{
    if (sourceDir.isEmpty() || !QFile::exists(sourceDir + u"/userChrome.css"_s))
        return false;
    QSettings profiles(firefoxDir + u"/profiles.ini"_s, QSettings::IniFormat);
    bool changed = false;
    for (const QString &group : profiles.childGroups()) {
        if (!group.startsWith("Profile"_L1))
            continue;
        profiles.beginGroup(group);
        QString path = profiles.value(u"Path"_s).toString();
        if (profiles.value(u"IsRelative"_s, 1).toInt() == 1 && !path.isEmpty())
            path = firefoxDir + u'/' + path;
        profiles.endGroup();
        if (!path.isEmpty() && QDir(path).exists())
            changed = applyToProfile(path, sourceDir) || changed;
    }
    return changed;
}
