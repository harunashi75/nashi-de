#include "gtktheme.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace {

const QStringList Versions { u"gtk-3.0"_s, u"gtk-4.0"_s };

// La valeur d'une clé du groupe [Settings], dans le texte d'un settings.ini
QString valueOf(const QStringList &lines, const QString &key)
{
    bool inside = false;
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(u'['))
            inside = trimmed == "[Settings]"_L1;
        else if (inside && trimmed.startsWith(key + u'='))
            return trimmed.mid(key.size() + 1).trimmed();
    }
    return {};
}

// Remplace la clé dans [Settings] (ou l'y ajoute), le reste du fichier intact
bool setValue(QStringList &lines, const QString &key, const QString &value)
{
    if (valueOf(lines, key) == value)
        return false;
    const QString entry = key + u'=' + value;
    bool inside = false;
    int lastInside = -1;
    for (int i = 0; i < lines.size(); ++i) {
        const QString trimmed = lines.at(i).trimmed();
        if (trimmed.startsWith(u'[')) {
            inside = trimmed == "[Settings]"_L1;
        } else if (inside) {
            if (trimmed.startsWith(key + u'=')) {
                lines[i] = entry;
                return true;
            }
            if (!trimmed.isEmpty())
                lastInside = i;
        }
    }
    if (lastInside >= 0) {
        lines.insert(lastInside + 1, entry);
        return true;
    }
    if (!lines.isEmpty() && !lines.last().isEmpty())
        lines.append(QString());
    lines << u"[Settings]"_s << entry;
    return true;
}

}

QString NashiGtkTheme::themeName(bool dark)
{
    return dark ? u"Nashi"_s : u"NashiLight"_s;
}

QString NashiGtkTheme::current(const QString &configDir)
{
    QFile file(QDir(configDir).filePath(u"gtk-3.0/settings.ini"_s));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return valueOf(QString::fromUtf8(file.readAll()).split(u'\n'), u"gtk-theme-name"_s);
}

bool NashiGtkTheme::apply(const QString &configDir, bool dark)
{
    bool changed = false;
    for (const QString &version : Versions) {
        const QString path = QDir(configDir).filePath(version + u"/settings.ini"_s);
        QStringList lines;
        if (QFile file(path); file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            lines = QString::fromUtf8(file.readAll()).split(u'\n');
            // Le saut de ligne final ne fait pas une ligne de plus
            if (!lines.isEmpty() && lines.last().isEmpty())
                lines.removeLast();
        }
        bool here = setValue(lines, u"gtk-theme-name"_s, themeName(dark));
        here = setValue(lines, u"gtk-application-prefer-dark-theme"_s, dark ? u"true"_s : u"false"_s) || here;
        if (!here)
            continue;
        QDir().mkpath(QFileInfo(path).path());
        QSaveFile out(path);
        if (out.open(QIODevice::WriteOnly | QIODevice::Text) && out.write((lines.join(u'\n') + u'\n').toUtf8()) >= 0
            && out.commit())
            changed = true;
    }
    return changed;
}

void NashiGtkTheme::applyDesktopSettings(bool dark)
{
    const QString gsettings = QStandardPaths::findExecutable(u"gsettings"_s);
    if (gsettings.isEmpty())
        return;
    const auto set = [&gsettings](const QString &key, const QString &value) {
        QProcess::startDetached(gsettings, { u"set"_s, u"org.gnome.desktop.interface"_s, key, value });
    };
    set(u"gtk-theme"_s, themeName(dark));
    set(u"color-scheme"_s, dark ? u"prefer-dark"_s : u"prefer-light"_s);
}
