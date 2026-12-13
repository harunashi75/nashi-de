#pragma once

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

// Interface éphémère : ce qu'une capacité sait régler, décrit en quatre
// formes que le bureau dessine sur le moment (EphemeralWindow.qml). Une
// capacité ne dessine rien : elle déclare, et chaque geste revient à Core
// comme une demande ordinaire (« volume » 42, « theme.dark », …).
//
//  - level  : un niveau de 0 à 100, un trait et un point ;
//  - switch : deux états, le même trait avec deux arrêts ;
//  - choice : des mots (ou des couleurs), le choisi souligné ;
//  - list   : quelques lignes, chacune une demande (comme celles de la barre) ;
//  - info   : un texte, avec ou sans actions (la lecture en cours).
//
// Toute forme peut porter « hint » (une ligne discrète dessous) et
// « actions » ([{ label, kind, value }], des mots cliquables).
namespace Core::Controls {

using namespace Qt::StringLiterals;

inline QVariantMap level(const QString &id, const QString &label, int value, const QString &text,
                         const QString &set, int minimum = 0)
{
    return { { u"type"_s, u"level"_s }, { u"id"_s, id }, { u"label"_s, label }, { u"value"_s, value },
             { u"text"_s, text }, { u"set"_s, set }, { u"min"_s, minimum } };
}

// « words » : le mot de l'état éteint, puis celui de l'état allumé
inline QVariantMap toggle(const QString &id, const QString &label, bool on, const QStringList &words,
                          const QString &setOn, const QString &setOff, const QString &hint = {})
{
    return { { u"type"_s, u"switch"_s }, { u"id"_s, id }, { u"label"_s, label }, { u"on"_s, on },
             { u"words"_s, words }, { u"text"_s, words.value(on ? 1 : 0) }, { u"setOn"_s, setOn },
             { u"setOff"_s, setOff }, { u"hint"_s, hint } };
}

// Un choix : son mot, sa demande et sa valeur ; « color » le montre en point
inline QVariantMap option(const QString &label, const QString &kind, const QString &value = {},
                          bool active = false, const QString &color = {})
{
    QVariantMap map { { u"label"_s, label }, { u"kind"_s, kind }, { u"value"_s, value }, { u"active"_s, active } };
    if (!color.isEmpty())
        map.insert(u"color"_s, color);
    return map;
}

inline QVariantMap choice(const QString &id, const QString &label, const QVariantList &options)
{
    QString text;
    for (const QVariant &entry : options) {
        if (entry.toMap().value(u"active"_s).toBool())
            text = entry.toMap().value(u"label"_s).toString();
    }
    return { { u"type"_s, u"choice"_s }, { u"id"_s, id }, { u"label"_s, label }, { u"text"_s, text },
             { u"options"_s, options } };
}

// Une ligne de liste : { title, info, kind, value, ui, active }, la même
// forme que les lignes de la barre (« ui » : « password:<ssid> »…)
inline QVariantMap item(const QString &title, const QString &info, const QString &kind = {},
                        const QString &value = {}, bool active = false, const QString &ui = {})
{
    return { { u"title"_s, title }, { u"info"_s, info }, { u"kind"_s, kind }, { u"value"_s, value },
             { u"active"_s, active }, { u"ui"_s, ui } };
}

inline QVariantMap list(const QString &id, const QString &label, const QVariantList &items,
                        const QString &hint = {})
{
    return { { u"type"_s, u"list"_s }, { u"id"_s, id }, { u"label"_s, label }, { u"items"_s, items },
             { u"hint"_s, hint } };
}

inline QVariantMap action(const QString &label, const QString &kind, const QString &value = {})
{
    return { { u"label"_s, label }, { u"kind"_s, kind }, { u"value"_s, value } };
}

inline QVariantMap info(const QString &id, const QString &label, const QString &text,
                        const QVariantList &actions = {}, const QString &hint = {})
{
    return { { u"type"_s, u"info"_s }, { u"id"_s, id }, { u"label"_s, label }, { u"text"_s, text },
             { u"actions"_s, actions }, { u"hint"_s, hint } };
}

// La phrase courte d'un contrôle : « 42 · Casque · ouvert »
inline QString summary(const QVariantList &parts)
{
    QStringList words;
    for (const QVariant &entry : parts) {
        const QVariantMap part = entry.toMap();
        const QString type = part.value(u"type"_s).toString();
        if (type == "list"_L1) {
            for (const QVariant &row : part.value(u"items"_s).toList()) {
                if (row.toMap().value(u"active"_s).toBool())
                    words.append(row.toMap().value(u"title"_s).toString());
            }
            continue;
        }
        const QString text = part.value(u"text"_s).toString();
        if (!text.isEmpty())
            words.append(text);
    }
    return words.join(u" · "_s);
}

}
