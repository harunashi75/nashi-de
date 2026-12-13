#pragma once

#include "activities.h"
#include "nashicore.h"

#include <QDateTime>
#include <QObject>

#include <functional>

namespace Core {

// Les objets et les verbes : « ça », c'est ce qu'on a devant soi. Le fichier
// ouvert dans la fenêtre au premier plan, la page de Nashi Web, sinon ce
// qu'on vient de télécharger ou de copier. On agit dessus avec un verbe :
// « compresse ça », « envoie ça à lea@exemple.fr », « range ça dans
// Documents », « renomme ça en budget ». Taper « ça » montre ce que c'est et
// les seuls verbes qui ont un sens pour lui.
class Objects : public QObject
{
    Q_OBJECT

public:
    // Ce que « ça » désigne
    struct Thing {
        QString kind;       // « file », « folder », « web », « text » ; vide : rien
        QString path;       // fichier ou dossier
        QString url;
        QString title;
        QString text;
        QString origin;     // « ouvert dans PDF », « téléchargé », « copié »
    };

    struct Sources {
        // Ce que montre la dernière fenêtre au premier plan (hors bureau)
        std::function<Activities::Item()> active;
        // Le dernier téléchargement récent : chemin, vide sinon
        std::function<QString()> recentDownload;
        // Le dernier texte copié
        std::function<QString()> clipboard;
        std::function<QString(const QString &desktopId)> appName;
        std::function<bool(const QString &program, const QStringList &arguments)> run;
        std::function<void(const QString &text)> copyText;
        std::function<bool(const QString &path)> openPath;
    };

    explicit Objects(const Sources &sources, QObject *parent = nullptr);

    Thing current() const;
    // Les verbes qui ont un sens pour cet objet, dans l'ordre où les montrer
    static QStringList verbs(const Thing &thing);
    // Une chose désignée par un chemin, une adresse ou un texte
    static Thing classify(const QString &value, const QString &origin);

    // « Documents », « ~/Projets », un dossier du dossier personnel
    static QString folderFor(const QString &name);

    void registerIn(NashiCore &core);

private:
    ActionResult runRequest(const Intent &intent);
    QVariantList answer(const Intent &intent) const;
    // Une cible précise, portée par la ligne choisie (« file:/chemin »)
    static Thing fromSpec(const QString &spec);
    static QString spec(const Thing &thing);
    Thing target(const Intent &intent, QString *parameter = nullptr) const;
    QString describe(const Thing &thing) const;
    static QString title(const QString &verb, const Thing &thing);
    static QString impossible(const QString &verb, const Thing &thing);
    static QString renamed(const Thing &thing, const QString &name);

    ActionResult compress(const Thing &thing);
    ActionResult send(const Thing &thing, const QString &to);
    ActionResult print(const Thing &thing);
    ActionResult copy(const Thing &thing);
    ActionResult rename(const Thing &thing, const QString &name);
    ActionResult move(const Thing &thing, const QString &where);
    ActionResult reveal(const Thing &thing);
    ActionResult note(const Thing &thing);
    ActionResult trash(const Thing &thing);
    ActionResult search(const Thing &thing);
    ActionResult restore(const QString &value);

    Sources m_sources;
    NashiCore *m_core = nullptr;
};

}
