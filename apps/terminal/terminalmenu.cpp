#include "terminalmenu.h"

#include "windowmetrics.h"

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
    // 1 px de bordure compris dans la marge
    layout->setContentsMargins(WindowMetrics::MenuPadding - 1, WindowMetrics::MenuPadding - 1,
        WindowMetrics::MenuPadding - 1, WindowMetrics::MenuPadding - 1);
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

void TerminalMenu::addSeparator()
{
    auto *line = new QFrame(itemParent());
    line->setObjectName(QStringLiteral("menuSeparator"));
    line->setFixedHeight(1);
    auto *holder = new QVBoxLayout;
    holder->setContentsMargins(10, 4, 10, 4);
    holder->addWidget(line);
    auto *wrapper = new QWidget(itemParent());
    wrapper->setLayout(holder);
    m_items->addWidget(wrapper);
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
