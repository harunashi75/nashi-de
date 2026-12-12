#pragma once

#include <QObject>
#include <QVariantList>

#include <optional>

// Saisie, calcul et historique de Nashi Calculator.
// L'expression est gardée en notation interne (* / . -) ; pretty()
// la convertit pour l'affichage (× ÷ ,).
class Calculator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString display READ display NOTIFY changed)
    Q_PROPERTY(QString previous READ previous NOTIFY changed)
    // Les plus récents d'abord : { expression, result }
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)

public:
    explicit Calculator(const QString &historyPath, QObject *parent = nullptr);

    QString display() const;
    QString previous() const { return pretty(m_previous); }
    QVariantList history() const { return m_history; }

    // Touches : 0-9 . ( ) + - * / % = C ⌫ ±
    Q_INVOKABLE void press(const QString &key);
    // Un calcul écrit d'un coup (« 15 % de 80 », « 12 × 3,5 ») : ajouté à
    // l'historique ; faux s'il ne se lit pas
    Q_INVOKABLE bool compute(const QString &expression);
    Q_INVOKABLE void forget(int index);
    // Reprend le résultat d'une entrée de l'historique
    Q_INVOKABLE void recall(int index);
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE static QString pretty(QString text);

    // Résultat arrondi à 12 chiffres, ou rien si l'expression est
    // invalide ou le résultat infini
    static std::optional<QString> evaluate(const QString &expression);

signals:
    void changed();
    void historyChanged();

private:
    void saveHistory();

    QString m_historyPath;
    QString m_expression;
    QString m_previous;
    QVariantList m_history;
    bool m_done = false;
    bool m_error = false;
};
