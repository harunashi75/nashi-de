#pragma once

#include <QFrame>

class QPushButton;
class QVBoxLayout;

// Le menu du terminal (« menu » du titre et clic droit), en Calme : la chose
// en petit et pâle, puis ses verbes, pâles et à l'encre au survol. Un panneau
// posé dans la fenêtre, rempli à chaque ouverture.
class TerminalMenu final : public QFrame
{
    Q_OBJECT

public:
    explicit TerminalMenu(QWidget *parent);

    // Vide le menu avant de le remplir de nouveau
    void clear();
    // L'intitulé pâle en tête : ce dont on parle (« ce terminal », « la sélection »)
    void addHeading(const QString &text);
    QPushButton *addItem(const QString &label);
    // Un blanc entre deux groupes de verbes, sans trait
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
