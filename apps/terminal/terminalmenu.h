#pragma once

#include <QFrame>

class QPushButton;
class QVBoxLayout;

// Le menu déroulant du terminal (menu de la barre de titre et clic droit) :
// un panneau posé dans la fenêtre, rempli à chaque ouverture.
class TerminalMenu final : public QFrame
{
    Q_OBJECT

public:
    explicit TerminalMenu(QWidget *parent);

    // Vide le menu avant de le remplir de nouveau
    void clear();
    QPushButton *addItem(const QString &label);
    void addSeparator();
    // Une ligne composée par l'appelant (le zoom), créée dans itemParent()
    void addRow(QWidget *row);
    QWidget *itemParent() const;

    // Place le menu à partir de son coin haut gauche, en coordonnées du
    // parent, sans en sortir
    void open(const QPoint &anchor);

private:
    QVBoxLayout *m_items = nullptr;
};
