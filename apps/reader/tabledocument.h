#pragma once

#include "odsfile.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// Le tableau ouvert : ses lignes pour la vue, et les gestes. Il s'enregistre
// seul, peu après chaque changement ; « annuler » revient en arrière.
class TableDocument : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QStringList columns READ columns NOTIFY columnsChanged)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY pathChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY pathChanged)
    Q_PROPERTY(QUrl url READ url NOTIFY pathChanged)
    Q_PROPERTY(bool onDisk READ onDisk NOTIFY pathChanged)
    Q_PROPERTY(bool readOnly READ readOnly NOTIFY pathChanged)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    // Change à chaque modification : pour recalculer totaux et cases
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    enum State { Kept, Writing, Failed, ChangedElsewhere };
    Q_ENUM(State)

    enum Role { RawRole = Qt::UserRole + 1, ShownRole };

    explicit TableDocument(QObject *parent = nullptr);
    ~TableDocument() override;

    // Faux : ce n'est pas un tableau lisible
    Q_INVOKABLE bool open(const QUrl &url);
    // Un tableau neuf dans « folder » (Documents si vide) ; le fichier n'est
    // écrit qu'au premier contenu
    Q_INVOKABLE void create(const QString &name, const QString &folder = {});

    Q_INVOKABLE void set(int row, int column, const QString &text);
    Q_INVOKABLE void addRow();
    Q_INVOKABLE void removeRow(int row);
    Q_INVOKABLE bool addColumn(const QString &name);
    Q_INVOKABLE void renameColumn(int column, const QString &name);
    Q_INVOKABLE bool removeColumn(int column);
    Q_INVOKABLE void sortBy(int column);
    // Des cases copiées ailleurs (séparées par des tabulations) ; faux si ce
    // n'est qu'un mot, à coller comme d'habitude
    Q_INVOKABLE bool paste(int row, int column, const QString &text);
    Q_INVOKABLE bool undo();
    // Renomme le fichier, sans en écraser un autre
    Q_INVOKABLE bool rename(const QString &name);
    Q_INVOKABLE void flush();
    // Une copie « excel », « pdf » ou « csv » à côté, sans rien écraser ;
    // LibreOffice la fabrique. Le résultat arrive par « exported »
    Q_INVOKABLE void exportAs(const QString &format);

    Q_INVOKABLE QStringList shownRow(int row) const { return data(index(row), ShownRole).toStringList(); }
    Q_INVOKABLE bool numeric(int column) const;
    // La somme d'une colonne de nombres, vide sinon
    Q_INVOKABLE QString total(int column) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QStringList columns() const { return m_sheet.columns; }
    int count() const { return int(m_sheet.rows.size()); }
    QString name() const;
    QString folder() const;
    QUrl url() const { return QUrl::fromLocalFile(m_path); }
    bool onDisk() const { return m_onDisk; }
    bool readOnly() const { return !m_sheet.complete; }
    State state() const { return m_state; }
    int revision() const { return m_revision; }

signals:
    void columnsChanged();
    void changed();
    void pathChanged();
    void stateChanged();
    // Nom du fichier créé, ou la raison de l'échec
    void exported(const QString &name, const QString &error);

private:
    void remember(const QString &gesture = {});
    void modified(bool structure);
    void cellsChanged();
    void save();
    void setState(State state);
    QStringList emptyRow() const;

    Ods::Sheet m_sheet;
    QString m_path;
    bool m_onDisk = false;
    QDateTime m_written;
    State m_state = Kept;
    int m_revision = 0;
    bool m_dirty = false;
    QList<Ods::Sheet> m_history;
    QString m_gesture;
    QTimer m_timer;
    // Refait à chaque changement
    mutable std::optional<Table::Evaluator> m_cells;
};
