#include "terminalmenu.h"

#include "windowmetrics.h"

#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

TerminalMenu::TerminalMenu(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("terminalMenuPanel"));
    setFixedWidth(WindowMetrics::MenuWidth);
    hide();
    auto *layout = new QVBoxLayout(this);
    // Comme le clic droit de la maquette : 8 px en haut et en bas, 16 sur
    // les côtés, 1 px de bordure compris
    layout->setContentsMargins(15, 7, 15, 7);
    auto *scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("menuScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("menuContent"));
    m_items = new QVBoxLayout(content);
    m_items->setContentsMargins(0, 0, 0, 0);
    m_items->setSpacing(WindowMetrics::MenuSpacing);
    scroll->setWidget(content);
    layout->addWidget(scroll);
}

void TerminalMenu::clear()
{
    while (auto *item = m_items->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

QWidget *TerminalMenu::itemParent() const
{
    return m_items->parentWidget();
}

QPushButton *TerminalMenu::addItem(const QString &label)
{
    auto *button = new QPushButton(label, itemParent());
    button->setCursor(Qt::PointingHandCursor);
    button->setObjectName(QStringLiteral("menuItem"));
    button->setFixedHeight(WindowMetrics::MenuItemHeight);
    m_items->addWidget(button);
    return button;
}

void TerminalMenu::addHeading(const QString &text)
{
    auto *heading = new QLabel(itemParent());
    heading->setObjectName(QStringLiteral("menuHeading"));
    heading->setTextFormat(Qt::PlainText);
    heading->setText(heading->fontMetrics().elidedText(text, Qt::ElideRight, width() - 32));
    heading->setContentsMargins(0, 2, 0, 6);
    m_items->addWidget(heading);
}

void TerminalMenu::addSeparator()
{
    m_items->addSpacing(8);
}

void TerminalMenu::addRow(QWidget *row)
{
    m_items->addWidget(row);
}

void TerminalMenu::open(const QPoint &anchor)
{
    m_items->addStretch();
    m_items->activate();
    const QMargins insets = contentsMargins() + layout()->contentsMargins();
    const int menuHeight = m_items->sizeHint().height() + insets.top() + insets.bottom();
    const QSize bounds = parentWidget()->size();
    resize(width(), qMin(menuHeight, bounds.height() - 16));
    move(qBound(8, anchor.x(), qMax(8, bounds.width() - width() - 8)),
        qBound(8, anchor.y(), qMax(8, bounds.height() - height() - 8)));
    show();
    raise();
}
