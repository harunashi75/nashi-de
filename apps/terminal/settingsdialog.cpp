#include "settingsdialog.h"

#include "ptysession.h"
#include "terminalstyle.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFontComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

// Interrupteur Calme (comme NSwitch) : un trait fin, un point qui glisse
class Switch final : public QCheckBox
{
public:
    Switch(const QColor &ink, const QColor &soft, const QColor &line, QWidget *parent)
        : QCheckBox(parent), m_ink(ink), m_soft(soft), m_line(line)
    {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
    }

    QSize sizeHint() const override { return {44, 32}; }

protected:
    bool hitButton(const QPoint &position) const override { return rect().contains(position); }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const qreal middle = height() / 2.0;
        painter.fillRect(QRectF(4, middle - 0.5, width() - 8, 1), hasFocus() ? m_soft : m_line);
        const qreal size = underMouse() ? 11 : 9;
        const qreal x = isChecked() ? width() - 4 - size : 4;
        painter.setPen(Qt::NoPen);
        painter.setBrush(isChecked() ? m_ink : m_soft);
        painter.drawEllipse(QRectF(x, middle - size / 2, size, size));
    }

private:
    QColor m_ink, m_soft, m_line;
};

}

bool TerminalSettingsDialog::edit(QWidget *parent, TerminalSettings &settings, const QColor &accent, bool dark)
{
    // Calme : l'accent ne sert plus ici (l'interrupteur est à l'encre)
    Q_UNUSED(accent);
    QDialog dialog(parent);
    dialog.setWindowTitle(tr("Réglages du terminal"));
    TerminalStyle::frameless(dialog);
    dialog.setFixedWidth(qMin(420, parent->width() - 20));
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(10);
    auto *title = new QLabel(dialog.windowTitle(), &dialog);
    title->setObjectName(QStringLiteral("dialogTitle"));
    layout->addWidget(title);

    auto *scroll = new QScrollArea(&dialog);
    scroll->setObjectName(QStringLiteral("menuScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *body = new QWidget(scroll);
    body->setObjectName(QStringLiteral("menuContent"));
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(10);
    scroll->setWidget(body);
    layout->addWidget(scroll, 1);

    // Calme : pas de carte, un intertitre pâle puis les lignes sur le papier
    const auto card = [&dialog, bodyLayout](const QString &heading) {
        auto *frame = new QFrame(&dialog);
        frame->setObjectName(QStringLiteral("section"));
        auto *column = new QVBoxLayout(frame);
        column->setContentsMargins(0, 14, 0, 4);
        column->setSpacing(8);
        auto *caption = new QLabel(heading.toLower(), frame);
        caption->setObjectName(QStringLiteral("sectionTitle"));
        column->addWidget(caption);
        bodyLayout->addWidget(frame);
        return column;
    };
    // Une ligne « libellé + interrupteur »
        const auto toggle = [&dialog, dark](QVBoxLayout *column, const QString &text, bool value) {
        auto *row = new QHBoxLayout;
        column->addLayout(row);
        auto *label = new QLabel(text, &dialog);
        label->setWordWrap(true);
        row->addWidget(label, 1);
        auto *sw = new Switch(QColor(dark ? QStringLiteral("#ecebe8") : QStringLiteral("#1c1c1b")),
            QColor(dark ? QStringLiteral("#8d8b86") : QStringLiteral("#7a7873")),
            QColor(dark ? QStringLiteral("#2a2a2b") : QStringLiteral("#dddbd6")), &dialog);
        sw->setAccessibleName(text);
        sw->setChecked(value);
        row->addWidget(sw);
        return sw;
    };
    const auto choice = [&dialog](QVBoxLayout *column, const QString &text, const QStringList &items, int current) {
        auto *row = new QHBoxLayout;
        column->addLayout(row);
        auto *label = new QLabel(text, &dialog);
        row->addWidget(label, 1);
        auto *combo = new QComboBox(&dialog);
        combo->addItems(items);
        combo->setCurrentIndex(current);
        combo->setAccessibleName(text);
        combo->setFixedWidth(170);
        label->setBuddy(combo);
        row->addWidget(combo);
        return combo;
    };

    auto *session = card(tr("Session"));
    auto *shellLabel = new QLabel(tr("Shell des nouveaux onglets"), &dialog);
    session->addWidget(shellLabel);
    auto *shell = new QLineEdit(settings.shell, &dialog);
    shell->setObjectName(QStringLiteral("shellPath"));
    shell->setPlaceholderText(tr("Shell par défaut ($SHELL)"));
    shellLabel->setBuddy(shell);
    session->addWidget(shell);

    auto *display = card(tr("Apparence"));
    // Valeur encadrée de « − » et « + », sans les flèches du système
    const auto number = [&dialog, display](const QString &label, int minimum, int maximum, int value, int step) {
        auto *row = new QHBoxLayout;
        row->setSpacing(6);
        auto *text = new QLabel(label, &dialog);
        row->addWidget(text, 1);
        auto *box = new QSpinBox(&dialog);
        box->setRange(minimum, maximum);
        box->setValue(value);
        box->setSingleStep(step);
        box->setButtonSymbols(QAbstractSpinBox::NoButtons);
        box->setAlignment(Qt::AlignCenter);
        box->setFixedSize(86, 30);
        box->setAccessibleName(label);
        text->setBuddy(box);
        const auto button = [&dialog, box](const QString &symbol, const QString &name, int direction) {
            auto *stepper = new QToolButton(&dialog);
            stepper->setText(symbol);
            stepper->setAccessibleName(name);
            stepper->setAutoRepeat(true);
            stepper->setFocusPolicy(Qt::NoFocus);
            stepper->setCursor(Qt::PointingHandCursor);
            stepper->setFixedSize(30, 30);
            QObject::connect(stepper, &QToolButton::clicked, box, [box, direction] { box->stepBy(direction); });
            return stepper;
        };
        row->addWidget(button(QStringLiteral("−"), tr("%1 : diminuer").arg(label), -1));
        row->addWidget(box);
        row->addWidget(button(QStringLiteral("+"), tr("%1 : augmenter").arg(label), 1));
        display->addLayout(row);
        return box;
    };
    auto *font = number(tr("Taille du texte"), TerminalSettings::MinimumFontSize, TerminalSettings::MaximumFontSize, settings.fontSize, 1);
    font->setSuffix(QStringLiteral(" px"));
    auto *spacing = number(tr("Interligne"), 0, TerminalSettings::MaximumLineSpacing, settings.lineSpacing, 1);
    spacing->setSuffix(QStringLiteral(" px"));
    auto *familyRow = new QHBoxLayout;
    display->addLayout(familyRow);
    auto *familyLabel = new QLabel(tr("Police"), &dialog);
    familyRow->addWidget(familyLabel, 1);
    auto *family = new QFontComboBox(&dialog);
    family->setFontFilters(QFontComboBox::MonospacedFonts);
    family->setEditable(false);
    family->setFixedWidth(170);
    family->setAccessibleName(tr("Police"));
    familyLabel->setBuddy(family);
    family->insertItem(0, tr("Police système"));
    family->insertSeparator(1);
    family->setCurrentIndex(settings.fontFamily.isEmpty() ? 0 : qMax(0, family->findText(settings.fontFamily)));
    familyRow->addWidget(family);

    auto *cursorCard = card(tr("Curseur"));
    auto *cursor = choice(cursorCard, tr("Forme"),
        {tr("Selon le programme"), tr("Bloc"), tr("Souligné"),
         tr("Barre")}, settings.cursorStyle);
    auto *blink = toggle(cursorCard, tr("Curseur clignotant"), settings.cursorBlink);

    auto *behavior = card(tr("Comportement"));
    auto *history = number(tr("Lignes de défilement"), 0, TerminalSettings::MaximumHistory, settings.historyLimit, 1000);
    // number() ajoute à « display » : on déplace la ligne dans la bonne carte
    behavior->addLayout(display->takeAt(display->count() - 1)->layout());
    auto *copyOnSelect = toggle(behavior, tr("Copier automatiquement la sélection"), settings.copyOnSelect);
    auto *middlePaste = toggle(behavior, tr("Coller avec le clic du milieu"), settings.middlePaste);
    auto *notifications = toggle(behavior, tr("Notifier les sonneries en arrière-plan"),
        settings.notifications);

    auto *error = new QLabel(&dialog);
    error->setObjectName(QStringLiteral("dialogError"));
    error->setWordWrap(true);
    error->hide();
    layout->addWidget(error);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(tr("enregistre"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("annule"));
    buttons->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("primary"));
    // Déjà habillé au calcul de sa taille : relire le style avec ce nom
    TerminalStyle::restyle(buttons->button(QDialogButtonBox::Save));
    for (auto *button : buttons->buttons()) {
        button->setIcon({});
        button->setCursor(Qt::PointingHandCursor);
    }
    auto *defaults = buttons->addButton(tr("par défaut"), QDialogButtonBox::ResetRole);
    defaults->setIcon({});
    defaults->setCursor(Qt::PointingHandCursor);
    QObject::connect(defaults, &QPushButton::clicked, &dialog, [=] {
        const TerminalSettings initial;
        font->setValue(initial.fontSize);
        spacing->setValue(initial.lineSpacing);
        family->setCurrentIndex(0);
        cursor->setCurrentIndex(initial.cursorStyle);
        blink->setChecked(initial.cursorBlink);
        history->setValue(initial.historyLimit);
        copyOnSelect->setChecked(initial.copyOnSelect);
        middlePaste->setChecked(initial.middlePaste);
        notifications->setChecked(initial.notifications);
    });
    layout->addWidget(buttons);
    // La zone défilante prend la hauteur de son contenu, dans les limites de la fenêtre
    scroll->setMinimumHeight(qMin(body->sizeHint().height() + 2, qMax(160, parent->height() - 220)));
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (!shell->text().trimmed().isEmpty() && PtySession::resolveShell(shell->text().trimmed()).isEmpty()) {
            error->setText(tr("Indiquez le chemin absolu d’un shell exécutable."));
            error->show();
            shell->setFocus();
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() != QDialog::Accepted)
        return false;
    settings.shell = shell->text().trimmed();
    settings.fontSize = font->value();
    settings.historyLimit = history->value();
    settings.notifications = notifications->isChecked();
    settings.lineSpacing = spacing->value();
    settings.fontFamily = family->currentIndex() <= 1 ? QString() : family->currentText();
    settings.cursorStyle = cursor->currentIndex();
    settings.cursorBlink = blink->isChecked();
    settings.copyOnSelect = copyOnSelect->isChecked();
    settings.middlePaste = middlePaste->isChecked();
    return true;
}
