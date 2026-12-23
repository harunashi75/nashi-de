#pragma once

#include "odtfile.h"

#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QTextDocument>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// La page ouverte (.odt) : le texte vit dans le QTextDocument d'un TextEdit,
// qu'on lui confie avec « attach ». Elle se garde seule, peu après chaque
// frappe ; les verbes (gras, titre, liste) agissent sur la sélection.
class PageDocument : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString name READ name NOTIFY pathChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY pathChanged)
    Q_PROPERTY(QUrl url READ url NOTIFY pathChanged)
    Q_PROPERTY(bool onDisk READ onDisk NOTIFY pathChanged)
    Q_PROPERTY(bool readOnly READ readOnly NOTIFY pathChanged)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(int words READ words NOTIFY changed)
    // Le titre est vide : « Un titre » se lit à sa place
    Q_PROPERTY(bool titleEmpty READ titleEmpty NOTIFY changed)
    // Début du paragraphe vide qui suit le titre vide d'une page neuve, -1 sinon
    Q_PROPERTY(int bodyStart READ bodyStart NOTIFY changed)

public:
    enum State { Kept, Writing, Failed, ChangedElsewhere };
    Q_ENUM(State)

    explicit PageDocument(QObject *parent = nullptr);
    ~PageDocument() override;

    // Le TextEdit (ou tout objet qui a « textDocument ») qui montre la page
    Q_INVOKABLE void attach(QObject *edit);
    // Faux : ce n'est pas une page lisible
    Q_INVOKABLE bool open(const QUrl &url);
    // Une page neuve dans « folder » (Documents si vide) ; le fichier n'est
    // écrit qu'au premier contenu
    Q_INVOKABLE void create(const QString &name, const QString &folder = {});

    // « gras », « italique », « titre », « texte » ou « liste » sur [start, end[
    Q_INVOKABLE void apply(const QString &verb, int start, int end);
    // Entrée : vrai si la page l'a prise (sortir d'une liste, quitter un titre)
    Q_INVOKABLE bool enter(int position);
    Q_INVOKABLE bool undo();
    Q_INVOKABLE void flush();
    // Une copie « word » ou « pdf » à côté, sans rien écraser ; LibreOffice la
    // fabrique. Le résultat arrive par « exported »
    Q_INVOKABLE void exportAs(const QString &format);

    QString name() const;
    QString folder() const;
    QUrl url() const { return QUrl::fromLocalFile(m_path); }
    bool onDisk() const { return m_onDisk; }
    bool readOnly() const { return !m_data.complete; }
    State state() const { return m_state; }
    int words() const;
    bool titleEmpty() const;
    int bodyStart() const;

signals:
    void pathChanged();
    void stateChanged();
    void changed();
    // Nom du fichier créé, ou la raison de l'échec
    void exported(const QString &name, const QString &error);

private:
    void populate();
    Odt::Text collect() const;
    void edited(int position, int removed, int added);
    void convert(int position, const QString &marker);
    void modified();
    void save();
    void setState(State state);

    QPointer<QTextDocument> m_doc;
    Odt::Text m_data;
    bool m_loaded = false;
    // Remplir le texte ne compte pas pour une frappe
    bool m_busy = false;
    QString m_path;
    bool m_onDisk = false;
    // Le nom du fichier se prend au titre, à la première écriture
    bool m_named = true;
    bool m_dirty = false;
    QDateTime m_written;
    State m_state = Kept;
    QTimer m_timer;
};
