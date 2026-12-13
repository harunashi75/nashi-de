#include "terminalwindow.h"

#include "intents.h"

#include "outputview.h"
#include "ptysession.h"
#include "settingsdialog.h"
#include "terminalmenu.h"
#include "terminalstyle.h"
#include "windowmetrics.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPointer>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

namespace {
const auto NewTab = QKeySequence(QStringLiteral("Ctrl+Shift+T"));
const auto CloseTab = QKeySequence(QStringLiteral("Ctrl+Shift+W"));
constexpr int ResizeMargin = 6;

using TerminalStyle::restyle;
using TerminalStyle::tintedGlyph;
}

class TerminalPage final : public QWidget
{
public:
    using QWidget::QWidget;

    PtySession *session = nullptr;
    OutputView *view = nullptr;
    QString title;
    bool hasBell = false;
    QElapsedTimer lastNotification;
};

TerminalWindow::TerminalWindow(const QString &directory, const QString &argumentError, const QString &command)
{
    setWindowTitle(QStringLiteral("Nashi Terminal"));
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    resize(820, 560);
    setMinimumSize(410, 280);

    m_surface = TerminalStyle::skySurface(this);
    m_surface->setObjectName(QStringLiteral("surface"));
    m_surface->setMouseTracking(true);
    setCentralWidget(m_surface);

    auto *frame = new QVBoxLayout(m_surface);
    frame->setContentsMargins(0, 0, 0, 0);
    frame->setSpacing(0);
    buildTitleBar(m_surface);
    frame->addWidget(m_titleBar);

    m_content = new QWidget(m_surface);
    m_content->setMouseTracking(true);
    frame->addWidget(m_content, 1);
    auto *content = m_content;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(WindowMetrics::ContentMargin, WindowMetrics::ContentTopMargin,
        WindowMetrics::ContentMargin, WindowMetrics::ContentMargin);
    layout->setSpacing(10);
    m_settings = TerminalSettings::load();
    buildTabBar(content, layout);

    m_message = new QLabel(argumentError, content);
    m_message->setObjectName(QStringLiteral("message"));
    m_message->setTextFormat(Qt::PlainText);
    m_message->setWordWrap(true);
    m_message->setVisible(!argumentError.isEmpty());
    layout->addWidget(m_message);

    buildSearchBar(content, layout);
    buildOutputPanel(content);
    layout->addWidget(m_output, 1);
    // Une seule carte : état en haut, sortie, puis pied discret
    auto *footer = new QWidget(m_output);
    buildFooter(footer);
    // Calme : ni nom d'onglet ni rappel des touches sous la sortie
    footer->hide();
    buildAskBar(content, layout);

    new QShortcut(NewTab, this, [this] { newTab(); });
    new QShortcut(CloseTab, this, [this] { requestCloseTab(m_current); });
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_PageDown), this, [this] { selectTab(1); });
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_PageUp), this, [this] { selectTab(-1); });
    for (int i = 0; i < 9; ++i) {
        new QShortcut(QKeySequence(Qt::ALT | (Qt::Key_1 + i)), this, [this, i] {
            if (i < m_tabs->count())
                switchTab(static_cast<TerminalPage *>(m_stack->widget(i)));
        });
    }
    new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+F")), this, [this] { showSearch(); });
    new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+L")), this, [this] { m_ask->setFocus(); });
    m_findNext = new QShortcut(QKeySequence(Qt::Key_F3), this, [this] { findOutput(false); });
    m_findPrevious = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_F3), this, [this] { findOutput(true); });
    m_findNext->setEnabled(false);
    m_findPrevious->setEnabled(false);
    auto *zoomIn = new QShortcut(QKeySequence(QStringLiteral("Ctrl++")), this, [this] { zoom(1); });
    zoomIn->setKeys({QKeySequence(QStringLiteral("Ctrl++")), QKeySequence(QStringLiteral("Ctrl+="))});
    new QShortcut(QKeySequence(QStringLiteral("Ctrl+-")), this, [this] { zoom(-1); });
    new QShortcut(QKeySequence(QStringLiteral("Ctrl+0")), this, [this] { zoom(0); });
    new QShortcut(QKeySequence(Qt::ALT | Qt::Key_F10), this, [this] { toggleMaximized(); });

    m_poll = new QTimer(this);
    m_poll->setInterval(160);
    connect(m_poll, &QTimer::timeout, this, &TerminalWindow::refreshControls);
    connect(&m_theme, &ThemeManager::darkChanged, this, &TerminalWindow::applyTheme);
    connect(&m_theme, &ThemeManager::paletteChanged, this, &TerminalWindow::applyTheme);
    connect(&m_theme, &ThemeManager::spatialChanged, this, &TerminalWindow::updateWindowButtons);
    updateWindowButtons();
    applyTheme();
    addTab(directory, command);
    m_poll->start();
    qApp->installEventFilter(this);
}

TerminalWindow::~TerminalWindow()
{
    qApp->removeEventFilter(this);
    for (int i = 0; i < m_stack->count(); ++i) {
        const auto *page = static_cast<const TerminalPage *>(m_stack->widget(i));
        if (page->session)
            disconnect(page->session, nullptr, this, nullptr);
    }
}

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

void TerminalWindow::propose(const QString &request)
{
    if (request.trimmed().isEmpty())
        return;
    m_command = proposeCommand(request);
    m_run->setVisible(!m_command.isEmpty());
    m_proposalText->setText(m_command.isEmpty() ? tr("Je ne connais pas encore cette demande.")
                                                : tr("Je propose :  ❯ %1").arg(m_command));
    m_proposal->show();
    m_ask->clear();
    if (!m_command.isEmpty())
        m_run->setFocus();
}

void TerminalWindow::runProposal()
{
    auto *session = m_current ? m_current->session : nullptr;
    if (!session || !session->running() || session->busy()) {
        m_proposalText->setText(tr("Une commande est en cours : attends qu’elle finisse."));
        return;
    }
    // La ligne déjà commencée est effacée (Ctrl+E, Ctrl+U) pour ne pas s'y coller
    session->write(QByteArray("\x05\x15") + m_command.toUtf8() + '\n');
    m_proposal->hide();
    focusInput();
}

bool TerminalWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (m_menu->isVisible()) {
        if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
            closeMenu();
            focusInput();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            auto *widget = qobject_cast<QWidget *>(watched);
            if (widget && widget != m_menuButton && widget != m_menu && !m_menu->isAncestorOf(widget))
                closeMenu();
        }
        if (event->type() == QEvent::Resize && watched == m_surface)
            closeMenu();
    }

    if (watched == m_search && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Escape) {
            hideSearch();
            return true;
        }
        if (key->key() == Qt::Key_Enter || key->key() == Qt::Key_Return) {
            findOutput(key->modifiers().testFlag(Qt::ShiftModifier));
            return true;
        }
    }

    if (event->type() == QEvent::Resize) {
        if (auto *dialog = qobject_cast<QDialog *>(watched)) {
            if (auto *surface = dialog->findChild<QFrame *>(QStringLiteral("dialogSurface"), Qt::FindDirectChildrenOnly))
                surface->resize(dialog->size());
        }
    }

    // Bords de redimensionnement : sur le cadre, la barre de titre et la
    // zone de contenu, dont les marges touchent les bords de la fenêtre.
    if (auto *frame = qobject_cast<QWidget *>(watched);
        frame && (frame == m_surface || frame == m_content || frame == m_titleBar)) {
        if (event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonPress) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            const auto edges = resizeEdges(frame->mapTo(this, mouse->position().toPoint()));
            if (event->type() == QEvent::MouseMove) {
                const bool horizontal = edges.testAnyFlags(Qt::LeftEdge | Qt::RightEdge);
                const bool vertical = edges.testAnyFlags(Qt::TopEdge | Qt::BottomEdge);
                if (horizontal && vertical) {
                    const bool forward = edges == (Qt::TopEdge | Qt::RightEdge) || edges == (Qt::BottomEdge | Qt::LeftEdge);
                    frame->setCursor(forward ? Qt::SizeBDiagCursor : Qt::SizeFDiagCursor);
                } else if (horizontal || vertical) {
                    frame->setCursor(horizontal ? Qt::SizeHorCursor : Qt::SizeVerCursor);
                } else {
                    frame->unsetCursor();
                }
            } else if (mouse->button() == Qt::LeftButton && edges && windowHandle()
                && windowHandle()->startSystemResize(edges)) {
                return true;
            }
        }
    }

    if (watched == m_titleBar) {
        if (event->type() == QEvent::Enter || event->type() == QEvent::Leave)
            QTimer::singleShot(0, this, &TerminalWindow::updateWindowButtons);
        if (event->type() == QEvent::MouseButtonDblClick
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            toggleMaximized();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton
            && windowHandle() && windowHandle()->startSystemMove())
            return true;
    }
    return QMainWindow::eventFilter(watched, event);
}

Qt::Edges TerminalWindow::resizeEdges(const QPoint &position) const
{
    if (isMaximized() || isFullScreen())
        return {};
    Qt::Edges edges;
    if (position.x() < ResizeMargin)
        edges |= Qt::LeftEdge;
    else if (position.x() >= width() - ResizeMargin)
        edges |= Qt::RightEdge;
    if (position.y() < ResizeMargin)
        edges |= Qt::TopEdge;
    else if (position.y() >= height() - ResizeMargin)
        edges |= Qt::BottomEdge;
    return edges;
}

void TerminalWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_content) {
        const int margin = width() <= WindowMetrics::CompactWidth
            ? WindowMetrics::CompactContentMargin : WindowMetrics::ContentMargin;
        m_content->layout()->setContentsMargins(margin, WindowMetrics::ContentTopMargin, margin, margin);
    }
}

void TerminalWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && m_maximize) {
        updateMaximizeButton();
        // Pas « maximized » : propriété de QWidget en lecture seule
        m_surface->setProperty("windowMaximized", isMaximized() || isFullScreen());
        restyle(m_surface);
    }
    if (event->type() == QEvent::ActivationChange && isActiveWindow() && m_current) {
        m_current->hasBell = false;
        updateTabLabel(m_current);
    }
}

void TerminalWindow::closeEvent(QCloseEvent *event)
{
    if (m_confirmingClose) {
        event->ignore();
        return;
    }
    bool running = false;
    for (int i = 0; i < m_stack->count() && !running; ++i)
        running = static_cast<TerminalPage *>(m_stack->widget(i))->session->hasJobs();
    if (running && !confirmTermination(tr("Des processus sont encore actifs. Fermer la fenêtre mettra fin à leurs sessions."),
            tr("Fermer la fenêtre")) && m_stack->count() > 0) {
        event->ignore();
        return;
    }
    m_closing = true;
    while (m_stack->count())
        removeTab(static_cast<TerminalPage *>(m_stack->widget(0)));
    event->accept();
}

void TerminalWindow::updateMaximizeButton()
{
    const bool maximized = isMaximized();
    m_maximize->setText(maximized ? tr("restaurer") : tr("agrandir"));
    m_maximize->setAccessibleName(maximized ? tr("Restaurer") : tr("Agrandir"));
}

void TerminalWindow::toggleMaximized()
{
    if (isMaximized())
        showNormal();
    else
        showMaximized();
}

void TerminalWindow::addTab(const QString &directory, const QString &command)
{
    auto *page = new TerminalPage(m_stack);
    page->session = new PtySession(page);
    page->view = new OutputView(page);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(page->view);

    connect(page->session, &PtySession::data, page->view, &OutputView::feed);
    connect(page->view, &OutputView::sizeChanged, page->session, &PtySession::resize);
    connect(page->view, &OutputView::sizeChanged, this, [this, page] {
        if (page == m_current && !m_searchBar->isHidden())
            findOutput(true, true);
    });
    connect(page->view, &OutputView::input, page->session, &PtySession::write);
    connect(page->view, &OutputView::linkActivated, this, [](const QUrl &url) { QDesktopServices::openUrl(url); });
    connect(page->view, &OutputView::contextMenuRequested, this, &TerminalWindow::showContextMenu);
    connect(page->view, &OutputView::zoomRequested, this, &TerminalWindow::zoom);
    connect(page->view, &OutputView::bell, this, [this, page] { notifyBell(page); });
    connect(page->view, &OutputView::alternateScreenChanged, this, [this, page] {
        if (page == m_current) {
            refreshControls();
            if (!m_searchBar->isHidden())
                findOutput(true, true);
            else if (page->view->alternateScreen() && !m_menu->isVisible())
                focusInput();
        }
    });
    connect(page->session, &PtySession::finished, this, [this, page] {
        if (m_stack->indexOf(page) >= 0)
            removeTab(page);
    });

    applyViewSettings(page);
    const QSize grid = page->view->gridSize();
    page->session->resize(grid.width(), grid.height());
    if (!page->session->start(directory, m_settings.shell)) {
        delete page;
        m_shellFailed = true;
        m_message->setText(tr("Impossible de démarrer le shell sélectionné. Vérifiez son chemin dans les réglages."));
        m_message->show();
        refreshControls();
        return;
    }

    if (m_shellFailed) {
        m_shellFailed = false;
        m_message->hide();
    }
    // Tapée comme au clavier : le shell la lit dès qu'il est prêt
    if (!command.trimmed().isEmpty())
        page->session->write(command.trimmed().toUtf8() + '\n');
    page->title = tr("Terminal %1").arg(m_nextTab++);
    {
        const QSignalBlocker blocker(m_tabs);
        m_stack->addWidget(page);
        const int index = m_tabs->addTab(page->title);
        auto *close = new QToolButton(m_tabs);
        close->setObjectName(QStringLiteral("closeTab"));
        close->setText(QStringLiteral("×"));
        close->setAccessibleName(tr("Fermer l’onglet"));
        close->setCursor(Qt::PointingHandCursor);
        close->setFocusPolicy(Qt::NoFocus);
        close->setFixedSize(32, 20);
        m_tabs->setTabButton(index, QTabBar::RightSide, close);
        m_tabRow->setVisible(m_tabs->count() > 1);
        connect(close, &QToolButton::clicked, page, [this, page] {
            emit m_tabs->tabCloseRequested(m_stack->indexOf(page));
        });
    }
    updateTabLabel(page);
    applyOutputColors(page);
    switchTab(page);
}

void TerminalWindow::newTab()
{
    if (m_closing)
        return;
    const auto *page = m_current;
    const QString path = page && page->session ? page->session->currentDirectory() : QString();
    addTab(QFileInfo(path).isDir() ? path : QDir::homePath());
}

void TerminalWindow::switchTab(TerminalPage *page)
{
    closeMenu();
    if (m_current && m_current != page)
        m_current->view->clearSearch();
    m_current = page;
    if (page) {
        const QSignalBlocker blocker(m_tabs);
        m_stack->setCurrentWidget(page);
        m_tabs->setCurrentIndex(m_stack->indexOf(page));
        page->hasBell = false;
        updateTabLabel(page);
    }
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (auto *close = m_tabs->tabButton(i, QTabBar::RightSide)) {
            close->setProperty("onSelected", i == m_tabs->currentIndex());
            restyle(close);
        }
    }
    refreshControls();
    if (page && !m_searchBar->isHidden()) {
        findOutput(true, true);
        m_search->setFocus();
    } else {
        focusInput();
    }
}

void TerminalWindow::selectTab(int offset)
{
    const int count = m_tabs->count();
    if (count > 1)
        m_tabs->setCurrentIndex((m_tabs->currentIndex() + count + offset) % count);
}

void TerminalWindow::updateTabLabel(TerminalPage *page)
{
    const int index = m_stack->indexOf(page);
    if (index < 0)
        return;
    m_tabs->setTabText(index, page->hasBell ? page->title + QStringLiteral(" •") : page->title);
}

bool TerminalWindow::confirmTermination(const QString &message, const QString &action)
{
    if (m_confirmingClose)
        return false;
    QScopedValueRollback confirming(m_confirmingClose, true);
    QMessageBox dialog(QMessageBox::Warning, tr("Processus en cours"), message,
        QMessageBox::Cancel, this);
    TerminalStyle::frameless(dialog);
    dialog.setIcon(QMessageBox::NoIcon);
    auto *accept = dialog.addButton(action, QMessageBox::DestructiveRole);
    dialog.setDefaultButton(QMessageBox::Cancel);
    dialog.button(QMessageBox::Cancel)->setText(tr("Annuler"));
    for (auto *button : dialog.buttons()) {
        button->setIcon({});
        button->setCursor(Qt::PointingHandCursor);
    }
    accept->setObjectName(QStringLiteral("destructive"));
    // Déjà habillé au calcul de sa taille : relire le style avec ce nom
    restyle(accept);
    dialog.exec();
    return dialog.clickedButton() == accept;
}

void TerminalWindow::requestCloseTab(TerminalPage *page)
{
    const QPointer<TerminalPage> target(page);
    if (!target || m_confirmingClose)
        return;
    if (target->session->hasJobs()
        && !confirmTermination(tr("Des processus tournent dans cet onglet. Fermer l’onglet mettra fin à la session."),
            tr("Fermer l’onglet"))) {
        if (m_stack->count() == 0)
            close();
        return;
    }
    if (target && m_stack->indexOf(target) >= 0)
        removeTab(target);
    else if (m_stack->count() == 0)
        close();
}

void TerminalWindow::closeForegroundProcess()
{
    const QPointer<TerminalPage> page(m_current);
    if (!page)
        return;
    const int process = page->session->foregroundProcess();
    if (process < 0)
        return;
    const bool confirmed = confirmTermination(tr("Arrêter le processus au premier plan de cet onglet ?"),
        tr("Arrêter le processus"));
    if (confirmed && page && m_stack->indexOf(page) >= 0)
        page->session->terminateForeground(process);
    if (m_stack->count() == 0)
        close();
    else
        focusInput();
}

void TerminalWindow::removeTab(TerminalPage *page)
{
    const int index = m_stack->indexOf(page);
    if (index < 0)
        return;
    disconnect(page->session, nullptr, this, nullptr);
    {
        const QSignalBlocker blocker(m_tabs);
        m_stack->removeWidget(page);
        m_tabs->removeTab(index);
        m_tabRow->setVisible(m_tabs->count() > 1);
    }
    if (page == m_current) {
        m_current = nullptr;
        if (!m_closing)
            switchTab(static_cast<TerminalPage *>(m_stack->widget(qMin(index, m_stack->count() - 1))));
    } else if (m_current) {
        const QSignalBlocker blocker(m_tabs);
        m_tabs->setCurrentIndex(m_stack->indexOf(m_current));
    }
    page->deleteLater();
    if (m_stack->count() == 0 && !m_closing && !m_confirmingClose)
        close();
}

void TerminalWindow::toggleMenu()
{
    if (m_menu->isVisible()) {
        closeMenu();
        focusInput();
        return;
    }

    m_menu->clear();
    m_menu->addHeading(tr("ce terminal"));

    auto *create = m_menu->addItem(tr("nouvel onglet"));
    create->setToolTip(NewTab.toString(QKeySequence::NativeText));
    connect(create, &QPushButton::clicked, this, [this] {
        closeMenu();
        newTab();
    });
    auto *closeTab = m_menu->addItem(tr("ferme l’onglet"));
    closeTab->setToolTip(CloseTab.toString(QKeySequence::NativeText));
    closeTab->setEnabled(m_current != nullptr);
    connect(closeTab, &QPushButton::clicked, this, [this] {
        closeMenu();
        requestCloseTab(m_current);
    });

    m_menu->addSeparator();
    auto *search = m_menu->addItem(tr("cherche…"));
    search->setToolTip(tr("Ctrl+Maj+F"));
    search->setEnabled(m_current != nullptr);
    connect(search, &QPushButton::clicked, this, &TerminalWindow::showSearch);

    auto *clear = m_menu->addItem(tr("efface l’affichage"));
    clear->setEnabled(m_current && m_current->session->running() && !m_current->view->alternateScreen());
    connect(clear, &QPushButton::clicked, this, [this] {
        closeMenu();
        clearOutput();
    });

    auto *stop = m_menu->addItem(tr("arrête le processus…"));
    stop->setEnabled(m_current && m_current->session->busy());
    connect(stop, &QPushButton::clicked, this, [this] {
        closeMenu();
        closeForegroundProcess();
    });

    m_menu->addSeparator();
    addZoomRow();
    m_menu->addSeparator();
    auto *settings = m_menu->addItem(tr("réglages…"));
    connect(settings, &QPushButton::clicked, this, &TerminalWindow::showSettings);

    // Aligné sous le bouton du menu, comme dans Lieux
    const QPoint anchor = m_menuButton->mapTo(this, QPoint(m_menuButton->width(), m_menuButton->height() + 8));
    m_menu->open(anchor - QPoint(m_menu->width(), 0));
    create->setFocus();
}

void TerminalWindow::showContextMenu(const QPoint &globalPosition)
{
    if (!m_current)
        return;
    closeMenu();
    m_menu->clear();
    OutputView *view = m_current->view;

    // Calme : la chose, puis seulement les verbes qui s'y appliquent
    // (design/calme/apps.html, #ctx)
    const bool selected = view->hasSelection();
    m_menu->addHeading(selected ? tr("la sélection") : tr("ce terminal"));
    const auto add = [this](const QString &label, const QString &shortcut, auto action) {
        auto *button = m_menu->addItem(label);
        button->setToolTip(shortcut);
        connect(button, &QPushButton::clicked, this, [this, action] {
            closeMenu();
            focusInput();
            action();
        });
    };
    if (selected)
        add(tr("copie"), tr("Ctrl+Maj+C"), [view] { view->copySelection(); });
    if (!QApplication::clipboard()->text().isEmpty())
        add(tr("colle"), tr("Ctrl+Maj+V"), [view] { view->paste(); });
    add(tr("sélectionne tout"), {}, [view] { view->selectAll(); });
    m_menu->addSeparator();
    add(tr("cherche…"), tr("Ctrl+Maj+F"), [this] { showSearch(); });
    if (!view->alternateScreen())
        add(tr("efface l’affichage"), {}, [this] { clearOutput(); });
    m_menu->addSeparator();
    add(tr("nouvel onglet"), NewTab.toString(QKeySequence::NativeText), [this] { newTab(); });
    add(tr("ferme l’onglet"), CloseTab.toString(QKeySequence::NativeText),
        [this] { requestCloseTab(m_current); });

    m_menu->open(mapFromGlobal(globalPosition));
}

void TerminalWindow::closeMenu()
{
    m_menu->hide();
    m_menuButton->setChecked(false);
}

void TerminalWindow::focusInput()
{
    if (m_current)
        m_current->view->setFocus();
}

void TerminalWindow::clearOutput()
{
    if (m_current)
        m_current->view->clearHistory();
    if (m_searchBar->isHidden())
        focusInput();
    else
        findOutput(true, true);
}

void TerminalWindow::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    m_statusDot->setProperty("busy", busy);
    restyle(m_statusDot);
}

void TerminalWindow::refreshControls()
{
    auto *session = m_current ? m_current->session : nullptr;
    const bool running = session && session->running();
    const bool busy = running && session->busy();
    setBusy(busy);

    // « nashi_os · bash · prêt » : le dossier à l'encre douce, le reste pâle
    const QString state = !session ? tr("indisponible")
        : !running ? tr("terminé")
        : busy ? tr("travaille") : tr("prêt");
    QString place;
    if (running) {
        const QString path = session->currentDirectory();
        place = path == QDir::homePath() ? QStringLiteral("~")
            : path.isEmpty() ? QString() : QFileInfo(path).fileName();
    }
    const bool dark = m_theme.dark();
    const QString soft = dark ? QStringLiteral("#8d8b86") : QStringLiteral("#7a7873");
    const QString faint = dark ? QStringLiteral("#64625e") : QStringLiteral("#a19f99");
    QStringList parts;
    if (!place.isEmpty())
        parts << QStringLiteral("<span style='color:%1'>%2</span>").arg(soft, place.toHtmlEscaped());
    if (session)
        parts << session->shellName().toHtmlEscaped();
    parts << state;
    const QString title = QStringLiteral("<span style='color:%1'>%2</span>").arg(faint, parts.join(QStringLiteral(" · ")));
    if (m_title && m_title->text() != title)
        m_title->setText(title);

    m_clear->setEnabled(running && !m_current->view->alternateScreen());

    if (!m_current)
        return;
    const QString footer = QStringLiteral("%1 · %2").arg(m_current->title, session->shellName());
    if (m_sessionLabel->text() != footer)
        m_sessionLabel->setText(footer);
}

void TerminalWindow::showSearch()
{
    closeMenu();
    if (!m_current)
        return;
    m_searchBar->show();
    m_findNext->setEnabled(true);
    m_findPrevious->setEnabled(true);
    m_search->setFocus();
    m_search->selectAll();
    findOutput(true, true);
}

void TerminalWindow::hideSearch()
{
    m_searchBar->hide();
    m_findNext->setEnabled(false);
    m_findPrevious->setEnabled(false);
    if (m_current)
        m_current->view->clearSearch();
    focusInput();
}

void TerminalWindow::findOutput(bool backwards, bool restart)
{
    const QString text = m_search->text();
    const bool found = m_current && m_current->view->findText(text, backwards, restart);
    m_searchStatus->setText(text.isEmpty() || found ? QString() : tr("rien"));
}

void TerminalWindow::notifyBell(TerminalPage *page)
{
    if (page == m_current && isActiveWindow()) {
        QApplication::beep();
        return;
    }
    if (!m_settings.notifications || m_stack->indexOf(page) < 0)
        return;
    page->hasBell = true;
    updateTabLabel(page);
    if (page->lastNotification.isValid() && page->lastNotification.elapsed() < 5000)
        return;
    page->lastNotification.start();

    auto message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"), QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("Notify"));
    message << QStringLiteral("Nashi Terminal") << uint(0) << QStringLiteral("org.nashi.Terminal")
            << tr("Sonnerie du terminal") << page->title << QStringList()
            << QVariantMap{{QStringLiteral("desktop-entry"), QStringLiteral("org.nashi.Terminal")}} << -1;
    QDBusConnection::sessionBus().asyncCall(message);
}

void TerminalWindow::showSettings()
{
    closeMenu();
    if (TerminalSettingsDialog::edit(this, m_settings, QColor(TerminalStyle::accent(m_theme.palette())),
            m_theme.dark())) {
        m_zoom = 0;
        m_settings.save();
        for (int i = 0; i < m_stack->count(); ++i)
            applyViewSettings(static_cast<TerminalPage *>(m_stack->widget(i)));
        if (!m_current)
            newTab();
        else if (!m_searchBar->isHidden())
            findOutput(true, true);
    }
    focusInput();
}

void TerminalWindow::applyViewSettings(TerminalPage *page)
{
    auto *view = page->view;
    view->setFontFamily(m_settings.fontFamily);
    view->setLineSpacing(m_settings.lineSpacing);
    view->setFontSize(m_settings.fontSize + m_zoom);
    view->setHistoryLimit(m_settings.historyLimit);
    view->setCursorStyle(m_settings.cursorStyle);
    view->setCursorBlink(m_settings.cursorBlink);
    view->setCopyOnSelect(m_settings.copyOnSelect);
    view->setMiddleClickPaste(m_settings.middlePaste);
}

void TerminalWindow::addZoomRow()
{
    auto *row = new QWidget(m_menu->itemParent());
    row->setFixedHeight(WindowMetrics::MenuItemHeight);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(WindowMetrics::MenuSpacing);
    auto *label = new QLabel(tr("taille"), row);
    label->setObjectName(QStringLiteral("zoomLabel"));
    layout->addWidget(label, 1);
    const auto button = [row, layout](const QString &text, const QString &name) {
        auto *b = new QPushButton(text, row);
        b->setObjectName(QStringLiteral("zoomButton"));
        b->setAccessibleName(name);
        b->setAutoRepeat(true);
        b->setFocusPolicy(Qt::NoFocus);
        b->setFixedHeight(WindowMetrics::MenuItemHeight);
        layout->addWidget(b);
        return b;
    };
    auto *minus = button(QStringLiteral("−"), tr("Zoom arrière"));
    minus->setFixedWidth(22);
    auto *percent = button(QString(), tr("Réinitialiser le zoom"));
    percent->setFixedWidth(48);
    percent->setToolTip(tr("Réinitialiser (Ctrl+0)"));
    auto *plus = button(QStringLiteral("+"), tr("Zoom avant"));
    plus->setFixedWidth(22);
    const auto refresh = [this, percent, minus, plus] {
        const int size = m_settings.fontSize + m_zoom;
        percent->setText(QStringLiteral("%1 %").arg(qRound(size * 100.0 / m_settings.fontSize)));
        minus->setEnabled(size > TerminalSettings::MinimumFontSize);
        plus->setEnabled(size < TerminalSettings::MaximumFontSize);
    };
    refresh();
    connect(minus, &QPushButton::clicked, this, [this, refresh] { zoom(-1); refresh(); });
    connect(plus, &QPushButton::clicked, this, [this, refresh] { zoom(1); refresh(); });
    connect(percent, &QPushButton::clicked, this, [this, refresh] { zoom(0); refresh(); });
    m_menu->addRow(row);
}

void TerminalWindow::zoom(int step)
{
    const int size = step ? qBound(TerminalSettings::MinimumFontSize, m_settings.fontSize + m_zoom + step,
        TerminalSettings::MaximumFontSize) : m_settings.fontSize;
    m_zoom = size - m_settings.fontSize;
    for (int i = 0; i < m_stack->count(); ++i)
        static_cast<TerminalPage *>(m_stack->widget(i))->view->setFontSize(size);
}

void TerminalWindow::applyOutputColors(TerminalPage *page)
{
    const bool dark = m_theme.dark();
    page->view->setColors(dark, QColor(TerminalStyle::accent(m_theme.palette())));
}

void TerminalWindow::applyTheme()
{
    const bool dark = m_theme.dark();
    const QString accent = TerminalStyle::accent(m_theme.palette());
    const QColor accentColor(accent);
    const QColor text(dark ? QStringLiteral("#ecebe8") : QStringLiteral("#1c1c1b"));
    setStyleSheet(TerminalStyle::styleSheet(dark, accent));
    TerminalStyle::paintSky(m_surface, dark, accent);

    updateMaximizeButton();
    refreshControls();
    for (int i = 0; i < m_stack->count(); ++i)
        applyOutputColors(static_cast<TerminalPage *>(m_stack->widget(i)));
}
