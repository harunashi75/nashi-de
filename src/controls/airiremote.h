#pragma once

#include <QObject>
#include <QString>

// Les demandes de la barre que seule Airi sait traiter, envoyées à
// org.nashi.Airi (démarrée par D-Bus au premier appel)
class AiriRemote : public QObject
{
    Q_OBJECT
    // Dernière demande envoyée et sa réponse
    Q_PROPERTY(QString asked READ asked NOTIFY changed)
    Q_PROPERTY(QString reply READ reply NOTIFY changed)
    // Airi attend un « oui » ou un choix
    Q_PROPERTY(bool awaiting READ awaiting NOTIFY changed)
    // Une demande est partie et Airi n'a pas encore répondu (Nashi Aura ondule)
    Q_PROPERTY(bool thinking READ thinking NOTIFY changed)

public:
    explicit AiriRemote(QObject *parent = nullptr);

    QString asked() const { return m_asked; }
    QString reply() const { return m_reply; }
    bool awaiting() const { return m_awaiting; }
    bool thinking() const { return m_thinking; }

    Q_INVOKABLE void ask(const QString &text);
    Q_INVOKABLE void clear();

signals:
    void changed();
    // Une application ou un dossier vient d'être ouvert
    void opened();

private:
    void set(const QString &asked, const QString &reply, bool awaiting, bool thinking = false);

    QString m_asked;
    QString m_reply;
    bool m_awaiting = false;
    bool m_thinking = false;
    quint64 m_generation = 0;
};
