#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class KJob;

// Informations de la fenêtre « Propriétés » : un ou plusieurs éléments locaux
class FileProperties : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString name MEMBER m_name NOTIFY changed)
    Q_PROPERTY(QString iconName MEMBER m_iconName NOTIFY changed)
    Q_PROPERTY(QString type MEMBER m_type NOTIFY changed)
    Q_PROPERTY(QString location MEMBER m_location NOTIFY changed)
    Q_PROPERTY(QString linkTarget MEMBER m_linkTarget NOTIFY changed)
    Q_PROPERTY(QString modified MEMBER m_modified NOTIFY changed)
    Q_PROPERTY(QString accessed MEMBER m_accessed NOTIFY changed)
    Q_PROPERTY(QString created MEMBER m_created NOTIFY changed)
    Q_PROPERTY(QString freeSpace MEMBER m_freeSpace NOTIFY changed)
    Q_PROPERTY(QString owner MEMBER m_owner NOTIFY changed)
    Q_PROPERTY(QString group MEMBER m_group NOTIFY changed)
    Q_PROPERTY(QString size READ size NOTIFY sizeChanged)
    Q_PROPERTY(QString contents READ contents NOTIFY sizeChanged)
    // Droits d'un élément unique ; -1 : pas de droits à afficher
    Q_PROPERTY(int ownerAccess READ ownerAccess NOTIFY changed)
    Q_PROPERTY(int groupAccess READ groupAccess NOTIFY changed)
    Q_PROPERTY(int otherAccess READ otherAccess NOTIFY changed)
    Q_PROPERTY(bool isDirectory MEMBER m_isDirectory NOTIFY changed)
    Q_PROPERTY(bool executable READ executable NOTIFY changed)
    Q_PROPERTY(bool editable MEMBER m_editable NOTIFY changed)

public:
    enum Who { Owner, Group, Others };
    Q_ENUM(Who)
    enum Access { NoAccess, ReadOnly, ReadWrite };
    Q_ENUM(Access)

    using QObject::QObject;
    ~FileProperties() override;

    QString size() const;
    QString contents() const;
    int ownerAccess() const { return access(Owner); }
    int groupAccess() const { return access(Group); }
    int otherAccess() const { return access(Others); }
    bool executable() const;

    Q_INVOKABLE void load(const QList<QUrl> &urls);
    // Arrête le calcul de taille en cours
    Q_INVOKABLE void stop();
    Q_INVOKABLE void setAccess(Who who, int access);
    Q_INVOKABLE void setExecutable(bool executable);

signals:
    void changed();
    void sizeChanged();
    void failed(const QString &message);

private:
    int access(Who who) const;
    void readMode();
    void applyMode(unsigned mode);

    QString m_path;
    QString m_name, m_iconName, m_type, m_location, m_linkTarget, m_modified, m_accessed, m_created;
    QString m_freeSpace, m_owner, m_group;
    QPointer<KJob> m_sizeJob;
    quint64 m_bytes = 0;
    quint64 m_files = 0;
    quint64 m_folders = 0;
    int m_mode = -1;
    bool m_counting = false;
    bool m_incomplete = false;
    bool m_showContents = false;
    bool m_isDirectory = false;
    bool m_editable = false;
};
