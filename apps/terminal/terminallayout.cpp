#include "terminalwindow.h"

// Ce que la fenêtre contient : la ligne du haut, les onglets, la recherche, la
// sortie et la ligne où l'on demande

#include "outputview.h"
#include "terminalmenu.h"
#include "terminalpage.h"
#include "terminalstyle.h"
#include "windowmetrics.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>


// Calme : au centre, une ligne pâle (le dossier, le shell, son état) ; à
// droite, « menu », et les mots de la fenêtre au survol du haut seulement
void TerminalWindow::buildTitleBar(QWidget *parent)
{
    m_titleBar = new QWidget(parent);
    m_titleBar->setFixedHeight(WindowMetrics::HeaderHeight);
    m_titleBar->setMouseTracking(true);
    auto *stack = new QStackedLayout(m_titleBar);
    stack->setStackingMode(QStackedLayout::StackAll);

    // Les mots, à droite
    auto *wordsLayer = new QWidget(m_titleBar);
    auto *row = new QHBoxLayout(wordsLayer);
    row->setContentsMargins(WindowMetrics::TitleLeftMargin, 0, WindowMetrics::TitleRightMargin + 4, 0);
    row->setSpacing(18);
    row->addStretch();

    const auto addWord = [this, wordsLayer, row](const QString &word, const QString &label) {
        auto *button = new QToolButton(wordsLayer);
        button->setText(word);
        button->setAccessibleName(label);
        button->setCursor(Qt::PointingHandCursor);
        button->setProperty("titleButton", true);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        row->addWidget(button);
        return button;
    };

    m_menuButton = addWord(tr("menu"), tr("Menu du terminal"));
    m_menuButton->setObjectName(QStringLiteral("terminalMenu"));
    m_menuButton->setCheckable(true);
    connect(m_menuButton, &QToolButton::clicked, this, &TerminalWindow::toggleMenu);
    row->addSpacing(4);

    m_menu = new TerminalMenu(parent);

    auto *minimize = addWord(tr("réduire"), tr("Réduire"));
    m_maximize = addWord(tr("agrandir"), tr("Agrandir"));
    auto *close = addWord(tr("fermer"), tr("Fermer"));
    minimize->setObjectName(QStringLiteral("minimize"));
    close->setObjectName(QStringLiteral("close"));
    connect(minimize, &QToolButton::clicked, this, &QWidget::showMinimized);
    connect(m_maximize, &QToolButton::clicked, this, &TerminalWindow::toggleMaximized);
    connect(close, &QToolButton::clicked, this, &QWidget::close);

    // Le titre, centré, par-dessus ; la souris passe au travers
    auto *titleLayer = new QWidget(m_titleBar);
    titleLayer->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *centre = new QHBoxLayout(titleLayer);
    centre->setContentsMargins(140, 0, 140, 0);
    m_title = new QLabel(titleLayer);
    m_title->setObjectName(QStringLiteral("title"));
    m_title->setTextFormat(Qt::RichText);
    m_title->setAlignment(Qt::AlignCenter);
    centre->addWidget(m_title, 1);

    stack->addWidget(wordsLayer);
    stack->addWidget(titleLayer);
    titleLayer->raise();
}

void TerminalWindow::updateWindowButtons()
{
    // Les mots de la fenêtre : au survol du haut, et jamais quand le
    // compositeur dispose les fenêtres
    const bool shown = !m_theme.managedWindows() && m_titleBar->underMouse();
    for (const char *name : {"minimize", "close"})
        m_titleBar->findChild<QToolButton *>(QLatin1String(name))->setVisible(shown);
    m_maximize->setVisible(shown);
}

void TerminalWindow::buildTabBar(QWidget *parent, QVBoxLayout *layout)
{
    auto *row = new QHBoxLayout;
    m_tabs = new QTabBar(parent);
    m_tabs->setObjectName(QStringLiteral("terminalTabs"));
    m_tabs->setAccessibleName(tr("Onglets du terminal"));
    m_tabs->setDrawBase(false);
    m_tabs->setExpanding(false);
    m_tabs->setElideMode(Qt::ElideRight);
    m_tabs->setUsesScrollButtons(true);
    row->addWidget(m_tabs, 1);
    auto *add = new QToolButton(parent);
    add->setText(tr("nouveau"));
    add->setObjectName(QStringLiteral("word"));
    add->setCursor(Qt::PointingHandCursor);
    add->setAccessibleName(tr("Nouvel onglet"));
    add->setToolTip(tr("Nouvel onglet (Ctrl+Maj+T)"));
    row->addWidget(add);
    m_tabRow = new QWidget(parent);
    m_tabRow->setLayout(row);
    row->setContentsMargins(0, 0, 0, 0);
    m_tabRow->hide();
    layout->addWidget(m_tabRow);

    connect(add, &QToolButton::clicked, this, &TerminalWindow::newTab);
    connect(m_tabs, &QTabBar::currentChanged, this, [this](int index) {
        if (index >= 0)
            switchTab(static_cast<TerminalPage *>(m_stack->widget(index)));
    });
    connect(m_tabs, &QTabBar::tabCloseRequested, this, [this](int index) {
        requestCloseTab(static_cast<TerminalPage *>(m_stack->widget(index)));
    });
}

void TerminalWindow::buildSearchBar(QWidget *parent, QVBoxLayout *layout)
{
    m_searchBar = new QWidget(parent);
    auto *row = new QHBoxLayout(m_searchBar);
    row->setContentsMargins(0, 0, 0, 0);
    m_search = new QLineEdit(m_searchBar);
    m_search->setObjectName(QStringLiteral("terminalSearch"));
    m_search->setAccessibleName(tr("Rechercher dans la sortie"));
    m_search->setPlaceholderText(tr("cherche dans la sortie"));
    row->addWidget(m_search, 1);
    m_searchStatus = new QLabel(m_searchBar);
    row->addWidget(m_searchStatus);
    const auto addButton = [this, row](const QString &symbol, const QString &label) {
        auto *button = new QToolButton(m_searchBar);
        button->setText(symbol);
        button->setToolTip(label);
        button->setAccessibleName(label);
        button->setFixedSize(28, 28);
        row->addWidget(button);
        return button;
    };
    auto *previous = addButton(QStringLiteral("↑"), tr("Résultat précédent (Maj+F3)"));
    auto *next = addButton(QStringLiteral("↓"), tr("Résultat suivant (F3)"));
    auto *close = addButton(QStringLiteral("×"), tr("Fermer la recherche (Échap)"));
    connect(previous, &QToolButton::clicked, this, [this] { findOutput(true); });
    connect(next, &QToolButton::clicked, this, [this] { findOutput(false); });
    connect(close, &QToolButton::clicked, this, &TerminalWindow::hideSearch);
    connect(m_search, &QLineEdit::textChanged, this, [this] { findOutput(true, true); });
    m_searchBar->hide();
    layout->addWidget(m_searchBar);
}

void TerminalWindow::buildOutputPanel(QWidget *parent)
{
    m_output = new QFrame(parent);
    m_output->setObjectName(QStringLiteral("outputPanel"));
    auto *column = new QVBoxLayout(m_output);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);

    // L'état du shell monte dans la ligne du haut : ces deux-là restent
    // cachés ; « efface » passe par le menu et le clic droit
    m_statusDot = new QLabel(m_output);
    m_statusDot->hide();
    m_status = new QLabel(m_output);
    m_status->hide();
    m_clear = new QPushButton(m_output);
    m_clear->hide();

    m_stack = new QStackedWidget(m_output);
    m_stack->setAccessibleName(tr("Résultats du terminal"));
    column->addWidget(m_stack, 1);
}

void TerminalWindow::buildFooter(QWidget *parent)
{
    auto *row = new QHBoxLayout(parent);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);

    m_sessionLabel = new QLabel(parent);
    m_sessionLabel->setObjectName(QStringLiteral("footer"));
    row->addWidget(m_sessionLabel, 1);

    auto *keys = new QLabel(tr("Ctrl+Maj+C Copier · Ctrl+Maj+V Coller"), parent);
    keys->setObjectName(QStringLiteral("footer"));
    row->addWidget(keys);
}

// On dit ce qu'on veut faire ; la commande est proposée, jamais lancée seule
void TerminalWindow::buildAskBar(QWidget *parent, QVBoxLayout *layout)
{
    m_proposal = new QWidget(parent);
    auto *row = new QHBoxLayout(m_proposal);
    row->setContentsMargins(6, 0, 6, 0);
    row->setSpacing(8);
    m_proposalText = new QLabel(m_proposal);
    m_proposalText->setObjectName(QStringLiteral("proposal"));
    m_proposalText->setTextFormat(Qt::PlainText);
    m_proposalText->setWordWrap(true);
    row->addWidget(m_proposalText, 1);
    m_run = new QPushButton(tr("lance"), m_proposal);
    m_run->setObjectName(QStringLiteral("run"));
    auto *dismiss = new QPushButton(tr("non"), m_proposal);
    dismiss->setObjectName(QStringLiteral("word"));
    for (QPushButton *button : {m_run, dismiss}) {
        button->setCursor(Qt::PointingHandCursor);
        row->addWidget(button);
    }
    m_proposal->hide();
    layout->addWidget(m_proposal);

    m_ask = new QLineEdit(parent);
    m_ask->setObjectName(QStringLiteral("ask"));
    m_ask->setAlignment(Qt::AlignCenter);
    m_ask->setPlaceholderText(tr("dis ce que tu veux faire"));
    m_ask->setAccessibleName(tr("Demander une commande"));
    layout->addWidget(m_ask);

    connect(m_ask, &QLineEdit::returnPressed, this, [this] { propose(m_ask->text()); });
    connect(m_run, &QPushButton::clicked, this, &TerminalWindow::runProposal);
    connect(dismiss, &QPushButton::clicked, this, [this] {
        m_proposal->hide();
        focusInput();
    });
}
