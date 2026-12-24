#pragma once

#include <QColor>
#include <QList>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

// Coloration de Nashi Editor, aux couleurs de la maquette
// (.ed-kw, .ed-str, .ed-num, .ed-comment, .ed-tag).
class SyntaxHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    enum Kind { Keyword, String, Number, Comment, Tag, Heading, Emphasis };

    explicit SyntaxHighlighter(QTextDocument *document);

    QString language() const { return m_language; }
    void setLanguage(const QString &language);

    bool dark() const { return m_dark; }
    void setDark(bool dark);
    void setAccent(const QColor &accent);

    // Couleur d'une catégorie, selon le mode clair ou sombre
    static QColor color(Kind kind, bool dark, const QColor &accent);

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule
    {
        QRegularExpression pattern;
        Kind kind;
        // Si non vide : début d'un passage qui peut couvrir plusieurs
        // lignes et se termine par ce texte (commentaire, chaîne…)
        QString end;
    };

    void buildRules();
    void updateFormats();
    // Cherche la fin d'un passage à partir de from ; -1 si absente
    qsizetype spanEnd(const Rule &rule, const QString &text, qsizetype from) const;

    QString m_language;
    bool m_dark = true;
    QColor m_accent { 0xe3c27e };
    QList<Rule> m_rules;
    QTextCharFormat m_formats[Emphasis + 1];
};
