#pragma once

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTime>

// La façon de parler d'Airi, sans modèle de langage : des phrases
// écrites d'avance (voice/fr.json, voice/en.json), choisies selon son
// caractère, son humeur, la familiarité et l'heure.
class Voice
{
public:
    struct Character {
        // Traits de personality.json, entre 0 et 1
        double warmth = 0;
        double playfulness = 0;
        double teasing = 0;
        bool humor = false;
        // mood.json et relationship.json
        double energy = 0.5;
        double familiarity = 0;
        QStringList topics;
        // « /humeur » de la conversation
        QString sessionMood;
        QString user;
        QString name;
    };

    explicit Voice(const QString &language = {});

    static Character character(const QJsonObject &personality, const QJsonObject &mood,
        const QJsonObject &relationship);
    // Registres permis : « warm », « playful », « calm »…
    static QStringList registers(const Character &character, const QTime &time);

    // Une phrase pour la situation, jamais la même deux fois de suite
    QString say(const QString &situation, const Character &character,
        const QTime &time = QTime::currentTime());
    // Toutes les phrases possibles pour cette situation
    QStringList phrases(const QString &situation, const Character &character, const QTime &time) const;
    // Une petite phrase devant une action, parfois ; vide le plus souvent
    QString flourish(bool failed, const Character &character);

    // La langue des phrases chargées (« fr », « en »…)
    QString language() const { return m_language; }

private:
    QJsonObject m_phrases;
    QString m_language;
    QHash<QString, QString> m_last;
};
