#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickTextDocument>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class SyntaxHighlighter;

// Fichiers et dossiers pour Nashi Editor
class EditorBackend : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString fixedFamily READ fixedFamily CONSTANT)
    Q_PROPERTY(QString homePath READ homePath CONSTANT)
    Q_PROPERTY(QStringList languages READ languages CONSTANT)
    // Raccourcis du sélecteur : { name, glyph, path }
    Q_PROPERTY(QVariantList places READ places CONSTANT)

public:
    using QObject::QObject;

    QString fixedFamily() const;
    QString homePath() const;
    QStringList languages() const;
    QVariantList places() const;

    // { text, error, encoding, crlf, modified, path, name, language }
    Q_INVOKABLE QVariantMap open(const QString &path) const;
    // { error, encoding, modified }
    Q_INVOKABLE QVariantMap save(const QString &path, const QString &text,
        const QString &encoding, bool crlf) const;
    Q_INVOKABLE qint64 modifiedTime(const QString &path) const;

    // Dossiers puis fichiers, triés, filtrés par nom : { name, path, isDir }
    Q_INVOKABLE QVariantList entries(const QString &folder, const QString &filter,
        bool showHidden) const;
    // L'arbre du projet à plat, en entrant dans les dossiers de « open » :
    // { name, path, isDir, depth, expanded }
    Q_INVOKABLE QVariantList tree(const QString &root, const QStringList &open, bool showHidden) const;
    // Palette : les positions des textes qui correspondent, meilleurs d'abord
    Q_INVOKABLE QList<int> rank(const QStringList &texts, const QString &query, int limit) const;
    // « // » ou « # » selon le langage, vide s'il ne se commente pas
    Q_INVOKABLE QString commentToken(const QString &language) const;
    // Le retrait de la ligne qui suit « before » après Entrée
    Q_INVOKABLE QString newLineIndent(const QString &before, const QString &unit) const;
    // Tous les fichiers du dossier (récursif, sans .git ni node_modules…),
    // au plus « limit » : { name, path, rel }
    Q_INVOKABLE QVariantList projectFiles(const QString &folder, bool showHidden, int limit) const;
    // Cherche « query » dans les fichiers texte du dossier :
    // { path, rel, line, text }, au plus « limit » résultats
    Q_INVOKABLE QVariantList searchProject(const QString &folder, const QString &query,
        bool caseSensitive, bool showHidden, int limit) const;
    // Pour la minicarte : [retrait, longueur, …] pour chaque ligne
    Q_INVOKABLE QVariantList minimap(QQuickTextDocument *document, int maxLines) const;
    // Lignes du document (sans compter le retour à la ligne automatique)
    Q_INVOKABLE int blockCount(QQuickTextDocument *document) const;
    Q_INVOKABLE QString parentFolder(const QString &path) const;
    Q_INVOKABLE QString fileName(const QString &path) const;
    Q_INVOKABLE QString join(const QString &folder, const QString &name) const;
    Q_INVOKABLE bool exists(const QString &path) const;
    Q_INVOKABLE bool isDir(const QString &path) const;
    // Chemin raccourci avec « ~ » pour l'affichage
    Q_INVOKABLE QString displayPath(const QString &path) const;
    Q_INVOKABLE QString languageFor(const QString &fileName) const;

    // Modifications groupées en une seule étape d'annulation
    // Remplace toutes les occurrences, renvoie leur nombre
    Q_INVOKABLE int replaceAll(QQuickTextDocument *document, const QString &find,
        const QString &replacement, bool caseSensitive) const;
    // { start, end } de l'occurrence suivante (ou précédente), en
    // reprenant au début (ou à la fin) ; start = -1 si aucune
    Q_INVOKABLE QVariantMap find(QQuickTextDocument *document, const QString &query,
        int from, bool backward, bool caseSensitive) const;
    Q_INVOKABLE int count(QQuickTextDocument *document, const QString &query,
        bool caseSensitive) const;
    // Lignes visibles entre top et top + height (coordonnées du
    // document) : { number, y, height }. Suit les lignes plus hautes
    // (caractères japonais, émojis) que la hauteur normale.
    Q_INVOKABLE QVariantList visibleLines(QQuickTextDocument *document, qreal top, qreal height) const;
    // { line, column, before } : before = début de la ligne jusqu'au curseur
    Q_INVOKABLE QVariantMap lineInfo(QQuickTextDocument *document, int position) const;

    // Position du début de la ligne (comptée à partir de 1)
    Q_INVOKABLE int lineStart(QQuickTextDocument *document, int line) const;

    // Ajoute ou retire un niveau d'indentation aux lignes [start, end] ;
    // renvoie { start, end } de la nouvelle sélection
    Q_INVOKABLE QVariantMap indent(QQuickTextDocument *document, int start, int end,
        bool remove, const QString &unit) const;
    // Commente ou décommente les lignes [start, end] avec « token » ;
    // renvoie { start, end } de la nouvelle sélection
    Q_INVOKABLE QVariantMap toggleComment(QQuickTextDocument *document, int start, int end,
        const QString &token) const;
};

// Colore le document d'un TextArea
class CodeHighlighter : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY documentChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY accentChanged)
    // Gros fichier : pas de coloration, pour rester fluide
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)

public:
    using QObject::QObject;

    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *document);
    QString language() const { return m_language; }
    void setLanguage(const QString &language);
    bool dark() const { return m_dark; }
    void setDark(bool dark);
    QColor accent() const { return m_accent; }
    void setAccent(const QColor &accent);
    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

signals:
    void documentChanged();
    void languageChanged();
    void darkChanged();
    void accentChanged();
    void enabledChanged();

private:
    void apply();

    QPointer<QQuickTextDocument> m_document;
    QPointer<SyntaxHighlighter> m_highlighter;
    QString m_language;
    bool m_dark = true;
    QColor m_accent { 0xe3c27e };
    bool m_enabled = true;
};
