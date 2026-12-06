#include "terminalwindow.h"

#include "outputview.h"
#include "ptysession.h"
#include "windowmetrics.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFontComboBox>
#include <QFontDatabase>
#include <QClipboard>
#include <QCloseEvent>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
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
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QScrollArea>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStyle>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

namespace {
const auto NewTab = QKeySequence(QStringLiteral("Ctrl+Shift+T"));
const auto CloseTab = QKeySequence(QStringLiteral("Ctrl+Shift+W"));
constexpr int ResizeMargin = 6;
constexpr int MinimumFontSize = 8;
constexpr int MaximumFontSize = 32;
constexpr int MaximumHistory = 100000;

// Pictogramme SVG blanc recoloré (barre de titre).
QPixmap tintedGlyph(const QString &path, const QColor &color, int size, qreal ratio)
{
    QPixmap pixmap = QIcon(path).pixmap(QSize(size, size), ratio);
    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(), color);
    return pixmap;
}

void restyle(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

// Fenêtre sans décoration du système, comme la fenêtre principale. Le fond
// arrondi est un panneau à part : une fenêtre translucide n'en peint pas.
void frameless(QDialog &dialog)
{
    dialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setAttribute(Qt::WA_TranslucentBackground);
    auto *surface = new QFrame(&dialog);
    surface->setObjectName(QStringLiteral("dialogSurface"));
    surface->lower();
}

// Interrupteur de la maquette (mêmes cotes que NSwitch)
class Switch final : public QCheckBox
{
public:
    Switch(const QColor &accent, const QColor &off, const QColor &knob, QWidget *parent)
        : QCheckBox(parent), m_accent(accent), m_off(off), m_knob(knob)
    {
        setCursor(Qt::PointingHandCursor);
    }

    QSize sizeHint() const override { return {46, 27}; }

protected:
    bool hitButton(const QPoint &position) const override { return rect().contains(position); }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(hasFocus() ? QPen(isChecked() ? QColor(QStringLiteral("#21183d")) : m_accent, 2)
                                  : QPen(Qt::NoPen));
        painter.setBrush(isChecked() ? m_accent : m_off);
        const QRectF track(1, 1, 44, 25);
        painter.drawRoundedRect(track, 12.5, 12.5);
        painter.setPen(Qt::NoPen);
        painter.setBrush(isChecked() ? QColor(QStringLiteral("#21183d")) : m_knob);
        painter.drawEllipse(QRectF(isChecked() ? 22 : 3, 3, 21, 21));
    }

private:
    QColor m_accent, m_off, m_knob;
};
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

    m_surface = new QWidget(this);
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
    const QSettings settings;
    m_shell = settings.value(QStringLiteral("shell")).toString();
    m_fontSize = qBound(MinimumFontSize, settings.value(QStringLiteral("fontSize"), 13).toInt(), MaximumFontSize);
    m_historyLimit = qBound(0, settings.value(QStringLiteral("scrollbackLines"), 10000).toInt(), MaximumHistory);
    m_notifications = settings.value(QStringLiteral("bellNotifications"), true).toBool();
    m_fontFamily = settings.value(QStringLiteral("fontFamily")).toString();
    m_lineSpacing = qBound(0, settings.value(QStringLiteral("lineSpacing"), 2).toInt(), 12);
    m_cursorStyle = qBound(0, settings.value(QStringLiteral("cursorStyle"), 0).toInt(), 3);
    m_cursorBlink = settings.value(QStringLiteral("cursorBlink"), false).toBool();
    m_copyOnSelect = settings.value(QStringLiteral("copyOnSelect"), false).toBool();
    m_middlePaste = settings.value(QStringLiteral("middleClickPaste"), true).toBool();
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
    m_output->layout()->addWidget(footer);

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

void TerminalWindow::buildTitleBar(QWidget *parent)
{
    m_titleBar = new QWidget(parent);
    m_titleBar->setFixedHeight(WindowMetrics::HeaderHeight);
    m_titleBar->setMouseTracking(true);
    auto *row = new QHBoxLayout(m_titleBar);
    row->setContentsMargins(WindowMetrics::TitleLeftMargin, 0, WindowMetrics::TitleRightMargin, 0);
    row->setSpacing(WindowMetrics::TitleButtonSpacing);

    m_titleIcon = new QLabel(m_titleBar);
    m_titleIcon->setFixedSize(WindowMetrics::TitleIconSize, WindowMetrics::TitleIconSize);
    m_titleIcon->setAlignment(Qt::AlignCenter);
    m_titleIcon->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(m_titleIcon);
    row->addSpacing(WindowMetrics::TitleIconSpacing - WindowMetrics::TitleButtonSpacing);
    auto *title = new QLabel(windowTitle(), m_titleBar);
    title->setObjectName(QStringLiteral("title"));
    title->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(title);
    row->addStretch();

    const auto addButton = [this, row](const QString &glyph, const QString &label) {
        auto *button = new QToolButton(m_titleBar);
        button->setText(glyph);
        button->setAccessibleName(label);
        button->setCursor(Qt::PointingHandCursor);
        button->setProperty("titleButton", true);
        button->setFixedSize(WindowMetrics::TitleButtonSize, WindowMetrics::TitleButtonSize);
        row->addWidget(button);
        return button;
    };

    m_menuButton = addButton({}, QStringLiteral("Menu du terminal"));
    m_menuButton->setObjectName(QStringLiteral("terminalMenu"));
    m_menuButton->setCheckable(true);
    m_menuButton->setFixedSize(WindowMetrics::TitleMenuButtonSize, WindowMetrics::TitleMenuButtonSize);
    connect(m_menuButton, &QToolButton::clicked, this, &TerminalWindow::toggleMenu);

    m_menu = new QFrame(parent);
    m_menu->setObjectName(QStringLiteral("terminalMenuPanel"));
    m_menu->setFixedWidth(WindowMetrics::MenuWidth);
    m_menu->hide();
    auto *menuLayout = new QVBoxLayout(m_menu);
    // 1 px de bordure compris dans la marge
    menuLayout->setContentsMargins(WindowMetrics::MenuPadding - 1, WindowMetrics::MenuPadding - 1,
        WindowMetrics::MenuPadding - 1, WindowMetrics::MenuPadding - 1);
    auto *scroll = new QScrollArea(m_menu);
    scroll->setObjectName(QStringLiteral("menuScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *menuContent = new QWidget(scroll);
    menuContent->setObjectName(QStringLiteral("menuContent"));
    m_menuItems = new QVBoxLayout(menuContent);
    m_menuItems->setContentsMargins(0, 0, 0, 0);
    m_menuItems->setSpacing(WindowMetrics::MenuSpacing);
    scroll->setWidget(menuContent);
    menuLayout->addWidget(scroll);

    auto *minimize = addButton({}, QStringLiteral("Réduire"));
    m_maximize = addButton({}, QStringLiteral("Agrandir"));
    auto *close = addButton({}, QStringLiteral("Fermer"));
    minimize->setObjectName(QStringLiteral("minimize"));
    close->setObjectName(QStringLiteral("close"));
    connect(minimize, &QToolButton::clicked, this, &QWidget::showMinimized);
    connect(m_maximize, &QToolButton::clicked, this, &TerminalWindow::toggleMaximized);
    connect(close, &QToolButton::clicked, this, &QWidget::close);
}

void TerminalWindow::buildTabBar(QWidget *parent, QVBoxLayout *layout)
{
    auto *row = new QHBoxLayout;
    m_tabs = new QTabBar(parent);
    m_tabs->setObjectName(QStringLiteral("terminalTabs"));
    m_tabs->setAccessibleName(QStringLiteral("Onglets du terminal"));
    m_tabs->setDrawBase(false);
    m_tabs->setExpanding(false);
    m_tabs->setElideMode(Qt::ElideRight);
    m_tabs->setUsesScrollButtons(true);
    row->addWidget(m_tabs, 1);
    auto *add = new QToolButton(parent);
    add->setText(QStringLiteral("+"));
    add->setAccessibleName(QStringLiteral("Nouvel onglet"));
    add->setToolTip(QStringLiteral("Nouvel onglet (Ctrl+Maj+T)"));
    add->setFixedSize(28, 28);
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
    m_search->setAccessibleName(QStringLiteral("Rechercher dans la sortie"));
    m_search->setPlaceholderText(QStringLiteral("Rechercher dans la sortie…"));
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
    auto *previous = addButton(QStringLiteral("↑"), QStringLiteral("Résultat précédent (Maj+F3)"));
    auto *next = addButton(QStringLiteral("↓"), QStringLiteral("Résultat suivant (F3)"));
    auto *close = addButton(QStringLiteral("×"), QStringLiteral("Fermer la recherche (Échap)"));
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
    column->setContentsMargins(18, 14, 18, 12);
    column->setSpacing(7);

    auto *header = new QHBoxLayout;
    header->setSpacing(7);
    m_statusDot = new QLabel(m_output);
    m_statusDot->setObjectName(QStringLiteral("statusDot"));
    m_statusDot->setFixedSize(7, 7);
    header->addWidget(m_statusDot);
    m_status = new QLabel(m_output);
    m_status->setObjectName(QStringLiteral("status"));
    header->addWidget(m_status, 1);
    m_clear = new QPushButton(QStringLiteral("Effacer"), m_output);
    m_clear->setObjectName(QStringLiteral("clear"));
    m_clear->setToolTip(QStringLiteral("Effacer le défilement de cet onglet"));
    m_clear->setCursor(Qt::PointingHandCursor);
    header->addWidget(m_clear);
    column->addLayout(header);

    m_stack = new QStackedWidget(m_output);
    m_stack->setAccessibleName(QStringLiteral("Résultats du terminal"));
    column->addWidget(m_stack, 1);
    connect(m_clear, &QPushButton::clicked, this, &TerminalWindow::clearOutput);
}

void TerminalWindow::buildFooter(QWidget *parent)
{
    auto *row = new QHBoxLayout(parent);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);

    m_sessionLabel = new QLabel(parent);
    m_sessionLabel->setObjectName(QStringLiteral("footer"));
    row->addWidget(m_sessionLabel, 1);

    auto *keys = new QLabel(QStringLiteral("Ctrl+Maj+C Copier · Ctrl+Maj+V Coller"), parent);
    keys->setObjectName(QStringLiteral("footer"));
    row->addWidget(keys);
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
    if (running && !confirmTermination(QStringLiteral("Des processus sont encore actifs. Fermer la fenêtre mettra fin à leurs sessions."),
            QStringLiteral("Fermer la fenêtre")) && m_stack->count() > 0) {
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
    const auto label = maximized ? QStringLiteral("Restaurer") : QStringLiteral("Agrandir");
    const auto icon = maximized ? QStringLiteral(":/qt/qml/NashiKit/icons/window-restore.svg")
                                : QStringLiteral(":/qt/qml/NashiKit/icons/window-maximize.svg");
    const QColor color(m_theme.dark() ? QStringLiteral("#e9e9f0") : QStringLiteral("#25243a"));
    m_maximize->setIcon(QIcon(tintedGlyph(icon, color, WindowMetrics::TitleGlyphSize, devicePixelRatioF())));
    m_maximize->setToolTip(label);
    m_maximize->setAccessibleName(label);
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
    if (!page->session->start(directory, m_shell)) {
        delete page;
        m_shellFailed = true;
        m_message->setText(QStringLiteral("Impossible de démarrer le shell sélectionné. Vérifiez son chemin dans les réglages."));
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
    page->title = QStringLiteral("Terminal %1").arg(m_nextTab++);
    {
        const QSignalBlocker blocker(m_tabs);
        m_stack->addWidget(page);
        const int index = m_tabs->addTab(page->title);
        auto *close = new QToolButton(m_tabs);
        close->setObjectName(QStringLiteral("closeTab"));
        close->setText(QStringLiteral("×"));
        close->setAccessibleName(QStringLiteral("Fermer l’onglet"));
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
    QMessageBox dialog(QMessageBox::Warning, QStringLiteral("Processus en cours"), message,
        QMessageBox::Cancel, this);
    frameless(dialog);
    dialog.setIcon(QMessageBox::NoIcon);
    auto *accept = dialog.addButton(action, QMessageBox::DestructiveRole);
    dialog.setDefaultButton(QMessageBox::Cancel);
    dialog.button(QMessageBox::Cancel)->setText(QStringLiteral("Annuler"));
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
        && !confirmTermination(QStringLiteral("Des processus tournent dans cet onglet. Fermer l’onglet mettra fin à la session."),
            QStringLiteral("Fermer l’onglet"))) {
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
    const bool confirmed = confirmTermination(QStringLiteral("Arrêter le processus au premier plan de cet onglet ?"),
        QStringLiteral("Arrêter le processus"));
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

    clearMenu();

    auto *create = addMenuItem(QStringLiteral("Nouvel onglet"));
    create->setToolTip(NewTab.toString(QKeySequence::NativeText));
    connect(create, &QPushButton::clicked, this, [this] {
        closeMenu();
        newTab();
    });
    auto *closeTab = addMenuItem(QStringLiteral("Fermer l’onglet"));
    closeTab->setToolTip(CloseTab.toString(QKeySequence::NativeText));
    closeTab->setEnabled(m_current != nullptr);
    connect(closeTab, &QPushButton::clicked, this, [this] {
        closeMenu();
        requestCloseTab(m_current);
    });

    addMenuSeparator();
    auto *search = addMenuItem(QStringLiteral("Rechercher…"));
    search->setToolTip(QStringLiteral("Ctrl+Maj+F"));
    search->setEnabled(m_current != nullptr);
    connect(search, &QPushButton::clicked, this, &TerminalWindow::showSearch);

    auto *stop = addMenuItem(QStringLiteral("Arrêter le processus…"));
    stop->setEnabled(m_current && m_current->session->busy());
    connect(stop, &QPushButton::clicked, this, [this] {
        closeMenu();
        closeForegroundProcess();
    });

    addMenuSeparator();
    addZoomRow();
    addMenuSeparator();
    auto *settings = addMenuItem(QStringLiteral("Réglages…"));
    connect(settings, &QPushButton::clicked, this, &TerminalWindow::showSettings);

    // Aligné sous le bouton du menu, comme dans Nashi Files
    const QPoint anchor = m_menuButton->mapTo(this, QPoint(m_menuButton->width(), m_menuButton->height() + 8));
    openMenu(anchor - QPoint(m_menu->width(), 0));
    create->setFocus();
}

void TerminalWindow::showContextMenu(const QPoint &globalPosition)
{
    if (!m_current)
        return;
    closeMenu();
    clearMenu();
    OutputView *view = m_current->view;

    const auto add = [this](const QString &label, const QString &shortcut, bool enabled, auto action) {
        auto *button = addMenuItem(label);
        button->setToolTip(shortcut);
        button->setEnabled(enabled);
        connect(button, &QPushButton::clicked, this, [this, action] {
            closeMenu();
            focusInput();
            action();
        });
    };
    add(QStringLiteral("Copier"), QStringLiteral("Ctrl+Maj+C"), view->hasSelection(),
        [view] { view->copySelection(); });
    add(QStringLiteral("Coller"), QStringLiteral("Ctrl+Maj+V"), !QApplication::clipboard()->text().isEmpty(),
        [view] { view->paste(); });
    add(QStringLiteral("Tout sélectionner"), {}, true, [view] { view->selectAll(); });
    addMenuSeparator();
    add(QStringLiteral("Rechercher…"), QStringLiteral("Ctrl+Maj+F"), true, [this] { showSearch(); });
    add(QStringLiteral("Effacer l’affichage"), {}, !view->alternateScreen(), [this] { clearOutput(); });
    addMenuSeparator();
    add(QStringLiteral("Nouvel onglet"), NewTab.toString(QKeySequence::NativeText), true, [this] { newTab(); });
    add(QStringLiteral("Fermer l’onglet"), CloseTab.toString(QKeySequence::NativeText), true,
        [this] { requestCloseTab(m_current); });

    openMenu(mapFromGlobal(globalPosition));
}

void TerminalWindow::clearMenu()
{
    while (auto *item = m_menuItems->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

QPushButton *TerminalWindow::addMenuItem(const QString &label)
{
    auto *button = new QPushButton(label, m_menuItems->parentWidget());
    button->setCursor(Qt::PointingHandCursor);
    button->setObjectName(QStringLiteral("menuItem"));
    button->setFixedHeight(WindowMetrics::MenuItemHeight);
    m_menuItems->addWidget(button);
    return button;
}

void TerminalWindow::addMenuSeparator()
{
    auto *line = new QFrame(m_menuItems->parentWidget());
    line->setObjectName(QStringLiteral("menuSeparator"));
    line->setFixedHeight(1);
    auto *holder = new QVBoxLayout;
    holder->setContentsMargins(10, 4, 10, 4);
    holder->addWidget(line);
    auto *wrapper = new QWidget(m_menuItems->parentWidget());
    wrapper->setLayout(holder);
    m_menuItems->addWidget(wrapper);
}

// Place le menu à partir de son coin haut gauche, sans sortir de la fenêtre.
void TerminalWindow::openMenu(const QPoint &anchor)
{
    m_menuItems->addStretch();
    m_menuItems->activate();
    const QMargins insets = m_menu->contentsMargins() + m_menu->layout()->contentsMargins();
    const int menuHeight = m_menuItems->sizeHint().height() + insets.top() + insets.bottom();
    m_menu->resize(m_menu->width(), qMin(menuHeight, height() - 16));
    m_menu->move(qBound(8, anchor.x(), qMax(8, width() - m_menu->width() - 8)),
        qBound(8, anchor.y(), qMax(8, height() - m_menu->height() - 8)));
    m_menu->show();
    m_menu->raise();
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

    const QString status = !session ? QStringLiteral("Session indisponible")
        : !running ? QStringLiteral("Session terminée")
        : busy ? QStringLiteral("Session locale · Commande en cours")
        : QStringLiteral("Session locale · Prêt");
    if (m_status->text() != status)
        m_status->setText(status);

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
    m_searchStatus->setText(text.isEmpty() || found ? QString() : QStringLiteral("Aucun résultat"));
}

void TerminalWindow::notifyBell(TerminalPage *page)
{
    if (page == m_current && isActiveWindow()) {
        QApplication::beep();
        return;
    }
    if (!m_notifications || m_stack->indexOf(page) < 0)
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
            << QStringLiteral("Sonnerie du terminal") << page->title << QStringList()
            << QVariantMap{{QStringLiteral("desktop-entry"), QStringLiteral("org.nashi.Terminal")}} << -1;
    QDBusConnection::sessionBus().asyncCall(message);
}

void TerminalWindow::showSettings()
{
    closeMenu();
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Réglages du terminal"));
    frameless(dialog);
    dialog.setFixedWidth(qMin(420, width() - 20));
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

    const auto card = [&dialog, bodyLayout](const QString &heading) {
        auto *frame = new QFrame(&dialog);
        frame->setObjectName(QStringLiteral("card"));
        auto *column = new QVBoxLayout(frame);
        column->setContentsMargins(12, 12, 12, 12);
        column->setSpacing(8);
        auto *caption = new QLabel(heading, frame);
        caption->setObjectName(QStringLiteral("cardTitle"));
        QFont bold = caption->font();
        bold.setBold(true);
        caption->setFont(bold);
        column->addWidget(caption);
        bodyLayout->addWidget(frame);
        return column;
    };
    // Une ligne « libellé + interrupteur »
    const bool dark = m_theme.dark();
    const auto toggle = [this, &dialog, dark](QVBoxLayout *column, const QString &text, bool value) {
        auto *row = new QHBoxLayout;
        column->addLayout(row);
        auto *label = new QLabel(text, &dialog);
        label->setWordWrap(true);
        row->addWidget(label, 1);
        auto *sw = new Switch(QColor(accentName()),
            QColor(dark ? QStringLiteral("#20212b") : QStringLiteral("#f9f8ff")),
            QColor(dark ? QStringLiteral("#a6a8b9") : QStringLiteral("#68677a")), &dialog);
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

    auto *session = card(QStringLiteral("Session"));
    auto *shellLabel = new QLabel(QStringLiteral("Shell des nouveaux onglets"), &dialog);
    session->addWidget(shellLabel);
    auto *shell = new QLineEdit(m_shell, &dialog);
    shell->setObjectName(QStringLiteral("shellPath"));
    shell->setPlaceholderText(QStringLiteral("Shell par défaut ($SHELL)"));
    shellLabel->setBuddy(shell);
    session->addWidget(shell);

    auto *display = card(QStringLiteral("Apparence"));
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
        row->addWidget(button(QStringLiteral("−"), label + QStringLiteral(" : diminuer"), -1));
        row->addWidget(box);
        row->addWidget(button(QStringLiteral("+"), label + QStringLiteral(" : augmenter"), 1));
        display->addLayout(row);
        return box;
    };
    auto *font = number(QStringLiteral("Taille du texte"), MinimumFontSize, MaximumFontSize, m_fontSize, 1);
    font->setSuffix(QStringLiteral(" px"));
    auto *spacing = number(QStringLiteral("Interligne"), 0, 12, m_lineSpacing, 1);
    spacing->setSuffix(QStringLiteral(" px"));
    auto *familyRow = new QHBoxLayout;
    display->addLayout(familyRow);
    auto *familyLabel = new QLabel(QStringLiteral("Police"), &dialog);
    familyRow->addWidget(familyLabel, 1);
    auto *family = new QFontComboBox(&dialog);
    family->setFontFilters(QFontComboBox::MonospacedFonts);
    family->setEditable(false);
    family->setFixedWidth(170);
    family->setAccessibleName(QStringLiteral("Police"));
    familyLabel->setBuddy(family);
    family->insertItem(0, QStringLiteral("Police système"));
    family->insertSeparator(1);
    family->setCurrentIndex(m_fontFamily.isEmpty() ? 0 : qMax(0, family->findText(m_fontFamily)));
    familyRow->addWidget(family);

    auto *cursorCard = card(QStringLiteral("Curseur"));
    auto *cursor = choice(cursorCard, QStringLiteral("Forme"),
        {QStringLiteral("Selon le programme"), QStringLiteral("Bloc"), QStringLiteral("Souligné"),
         QStringLiteral("Barre")}, m_cursorStyle);
    auto *blink = toggle(cursorCard, QStringLiteral("Curseur clignotant"), m_cursorBlink);

    auto *behavior = card(QStringLiteral("Comportement"));
    auto *history = number(QStringLiteral("Lignes de défilement"), 0, MaximumHistory, m_historyLimit, 1000);
    // number() ajoute à « display » : on déplace la ligne dans la bonne carte
    behavior->addLayout(display->takeAt(display->count() - 1)->layout());
    auto *copyOnSelect = toggle(behavior, QStringLiteral("Copier automatiquement la sélection"), m_copyOnSelect);
    auto *middlePaste = toggle(behavior, QStringLiteral("Coller avec le clic du milieu"), m_middlePaste);
    auto *notifications = toggle(behavior, QStringLiteral("Notifier les sonneries en arrière-plan"),
        m_notifications);

    auto *error = new QLabel(&dialog);
    error->setObjectName(QStringLiteral("dialogError"));
    error->setWordWrap(true);
    error->hide();
    layout->addWidget(error);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Enregistrer"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Annuler"));
    buttons->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("primary"));
    // Déjà habillé au calcul de sa taille : relire le style avec ce nom
    restyle(buttons->button(QDialogButtonBox::Save));
    for (auto *button : buttons->buttons()) {
        button->setIcon({});
        button->setCursor(Qt::PointingHandCursor);
    }
    auto *defaults = buttons->addButton(QStringLiteral("Par défaut"), QDialogButtonBox::ResetRole);
    defaults->setIcon({});
    defaults->setCursor(Qt::PointingHandCursor);
    connect(defaults, &QPushButton::clicked, &dialog, [=] {
        font->setValue(13);
        spacing->setValue(2);
        family->setCurrentIndex(0);
        cursor->setCurrentIndex(0);
        blink->setChecked(false);
        history->setValue(10000);
        copyOnSelect->setChecked(false);
        middlePaste->setChecked(true);
        notifications->setChecked(true);
    });
    layout->addWidget(buttons);
    // La zone défilante prend la hauteur de son contenu, dans les limites de la fenêtre
    scroll->setMinimumHeight(qMin(body->sizeHint().height() + 2, qMax(160, height() - 220)));
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (!shell->text().trimmed().isEmpty() && PtySession::resolveShell(shell->text().trimmed()).isEmpty()) {
            error->setText(QStringLiteral("Indiquez le chemin absolu d’un shell exécutable."));
            error->show();
            shell->setFocus();
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted) {
        m_shell = shell->text().trimmed();
        m_fontSize = font->value();
        m_zoom = 0;
        m_historyLimit = history->value();
        m_notifications = notifications->isChecked();
        m_lineSpacing = spacing->value();
        m_fontFamily = family->currentIndex() <= 1 ? QString() : family->currentText();
        m_cursorStyle = cursor->currentIndex();
        m_cursorBlink = blink->isChecked();
        m_copyOnSelect = copyOnSelect->isChecked();
        m_middlePaste = middlePaste->isChecked();
        QSettings settings;
        settings.setValue(QStringLiteral("fontFamily"), m_fontFamily);
        settings.setValue(QStringLiteral("lineSpacing"), m_lineSpacing);
        settings.setValue(QStringLiteral("cursorStyle"), m_cursorStyle);
        settings.setValue(QStringLiteral("cursorBlink"), m_cursorBlink);
        settings.setValue(QStringLiteral("copyOnSelect"), m_copyOnSelect);
        settings.setValue(QStringLiteral("middleClickPaste"), m_middlePaste);
        settings.setValue(QStringLiteral("shell"), m_shell);
        settings.setValue(QStringLiteral("fontSize"), m_fontSize);
        settings.setValue(QStringLiteral("scrollbackLines"), m_historyLimit);
        settings.setValue(QStringLiteral("bellNotifications"), m_notifications);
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
    view->setFontFamily(m_fontFamily);
    view->setLineSpacing(m_lineSpacing);
    view->setFontSize(m_fontSize + m_zoom);
    view->setHistoryLimit(m_historyLimit);
    view->setCursorStyle(m_cursorStyle);
    view->setCursorBlink(m_cursorBlink);
    view->setCopyOnSelect(m_copyOnSelect);
    view->setMiddleClickPaste(m_middlePaste);
}

void TerminalWindow::addZoomRow()
{
    auto *row = new QWidget(m_menuItems->parentWidget());
    row->setFixedHeight(WindowMetrics::MenuItemHeight);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(WindowMetrics::MenuSpacing);
    auto *label = new QLabel(QStringLiteral("Zoom"), row);
    label->setIndent(10);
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
    auto *minus = button(QStringLiteral("−"), QStringLiteral("Zoom arrière"));
    minus->setFixedWidth(30);
    auto *percent = button(QString(), QStringLiteral("Réinitialiser le zoom"));
    percent->setFixedWidth(60);
    percent->setToolTip(QStringLiteral("Réinitialiser (Ctrl+0)"));
    auto *plus = button(QStringLiteral("+"), QStringLiteral("Zoom avant"));
    plus->setFixedWidth(30);
    const auto refresh = [this, percent, minus, plus] {
        const int size = m_fontSize + m_zoom;
        percent->setText(QStringLiteral("%1 %").arg(qRound(size * 100.0 / m_fontSize)));
        minus->setEnabled(size > MinimumFontSize);
        plus->setEnabled(size < MaximumFontSize);
    };
    refresh();
    connect(minus, &QPushButton::clicked, this, [this, refresh] { zoom(-1); refresh(); });
    connect(plus, &QPushButton::clicked, this, [this, refresh] { zoom(1); refresh(); });
    connect(percent, &QPushButton::clicked, this, [this, refresh] { zoom(0); refresh(); });
    m_menuItems->addWidget(row);
}

void TerminalWindow::zoom(int step)
{
    const int size = step ? qBound(MinimumFontSize, m_fontSize + m_zoom + step, MaximumFontSize) : m_fontSize;
    m_zoom = size - m_fontSize;
    for (int i = 0; i < m_stack->count(); ++i)
        static_cast<TerminalPage *>(m_stack->widget(i))->view->setFontSize(size);
}

QString TerminalWindow::accentName() const
{
    return QHash<QString, QString> {
        { QStringLiteral("lilac"), QStringLiteral("#b7a8ff") },
        { QStringLiteral("mint"), QStringLiteral("#9bd8c3") },
        { QStringLiteral("rose"), QStringLiteral("#ffb5c7") },
        { QStringLiteral("sky"), QStringLiteral("#a8d2ff") },
        { QStringLiteral("sun"), QStringLiteral("#f6d08b") },
    }.value(m_theme.palette(), QStringLiteral("#b7a8ff"));
}

void TerminalWindow::applyOutputColors(TerminalPage *page)
{
    const bool dark = m_theme.dark();
    const QColor accent(accentName());
    page->view->setColors(dark, accent);
}

void TerminalWindow::applyTheme()
{
    const bool dark = m_theme.dark();
    const QString panel = dark ? QStringLiteral("#20212b") : QStringLiteral("#f9f8ff");
    const QString surface = dark ? QStringLiteral("#2c2e3b") : QStringLiteral("#eae8f4");
    const QString text = dark ? QStringLiteral("#e9e9f0") : QStringLiteral("#25243a");
    const QString muted = dark ? QStringLiteral("#a6a8b9") : QStringLiteral("#68677a");
    const QString hover = dark ? QStringLiteral("#363848") : QStringLiteral("#dfdcee");
    const QString border = dark ? QStringLiteral("#434454") : QStringLiteral("#ded9ec");
    const QString accent = accentName();
    const QColor accentColor(accent);
    // Qt dessine des coins carrés dès que le rayon dépasse la moitié de la
    // hauteur : les min-height gardent les arrondis quelle que soit la police.
    QString style = QStringLiteral(R"(
        QWidget#surface { background: %1; border: 1px solid %7; border-radius: @window; }
        QWidget#surface[windowMaximized="true"] { border: 0; border-radius: 0; }
        QLabel { color: %3; }
        QLabel#title { font-size: 14px; font-weight: 700; }
        QTabBar::tab { background: %2; color: %4; border: 1px solid transparent;
                       border-radius: @control; padding: 8px 14px; margin-right: 6px; min-height: 18px; }
        QTabBar::tab:selected { background: %5; color: #21183d; }
        QTabBar::tab:hover:!selected { background: %6; }
        QLineEdit#terminalSearch { background: %2; color: %3; border: 1px solid %7;
                                   border-radius: @control; padding: 6px 10px; min-height: 20px; }
        QLabel#message, QLabel#status { color: %4; font-size: 12px; }
        QLabel#footer { color: %4; font-size: 11px; }
        QLabel#statusDot { background: #8bcba4; border-radius: 3px; }
        QLabel#statusDot[busy="true"] { background: %5; }
        QFrame#outputPanel { background: %2; border: 1px solid transparent; border-radius: @card; }
        QPushButton#clear { background: %1; color: %3; border: 1px solid transparent; border-radius: @item;
                            padding: 5px 11px; font-size: 12px; min-height: 18px; }
        QPushButton#clear:hover { background: %6; }
        QPushButton#clear:focus { border-color: %5; }
        QPushButton#clear:disabled { color: %4; }
        QToolButton { background: %2; color: %3; border: 1px solid transparent; border-radius: 14px; font-size: 16px; }
        QToolButton:hover, QToolButton:pressed { background: %6; }
        QToolButton:focus { border-color: %5; }
        QToolButton:checked { background: %5; color: #21183d; }
        QToolButton[titleButton="true"] { background: @veil10; border-radius: 12px; padding: 0; }
        QToolButton[titleButton="true"]:hover { background: @veil15; }
        QToolButton[titleButton="true"]:pressed { background: @veil30; }
        QToolButton#terminalMenu { background: transparent; border-radius: @hamburger; }
        QToolButton#terminalMenu:hover { background: @veil10; }
        QToolButton#terminalMenu:checked, QToolButton#terminalMenu:pressed { background: @veil30; }
        QTabBar QToolButton#closeTab { background: transparent; color: %4; border: 0; border-radius: 6px;
                               margin: 0 7px; font-size: 14px; }
        QToolButton#closeTab:hover, QToolButton#closeTab:pressed { background: %6; }
        QTabBar QToolButton#closeTab[onSelected="true"] { color: #21183d; }
        QTabBar QToolButton#closeTab[onSelected="true"]:hover,
        QTabBar QToolButton#closeTab[onSelected="true"]:pressed { background: rgba(33, 24, 61, 40); }
        QFrame#terminalMenuPanel { background: %1; border: 1px solid %7; border-radius: @menu; }
        QScrollArea#menuScroll, QWidget#menuContent { background: %1; border: 0; }
        QFrame#menuSeparator { background: %7; border: 0; }
        QPushButton#menuItem { background: transparent; color: %3; border: 1px solid transparent; border-radius: 12px;
                               padding: 0 11px; text-align: left; font-size: 13px; }
        QPushButton#menuItem:hover, QPushButton#menuItem:focus { background: %2; }
        QPushButton#zoomButton { background: transparent; color: %3; border: 1px solid transparent; border-radius: 12px;
                                 padding: 0; text-align: center; font-size: 13px; }
        QPushButton#zoomButton:hover { background: %2; }
        QPushButton#zoomButton:disabled { color: %4; }
        QPushButton#menuItem:disabled { color: %4; }
        QFrame#outputPanel QScrollBar:vertical { background: transparent; width: 6px; margin: 4px 0; }
        QFrame#outputPanel QScrollBar::handle:vertical { background: %4; border-radius: 3px; min-height: 20px; }
        QFrame#outputPanel QScrollBar::add-line:vertical,
        QFrame#outputPanel QScrollBar::sub-line:vertical { height: 0; }
        QFrame#outputPanel QScrollBar::add-page:vertical,
        QFrame#outputPanel QScrollBar::sub-page:vertical { background: transparent; }
        QFrame#dialogSurface { background: %1; border: 1px solid %7; border-radius: @card; }
        QLabel#dialogTitle { font-size: 16px; font-weight: 600; }
        QLabel#dialogError { color: #ff7b8e; font-size: 12px; }
        QDialog QLabel { font-size: 12px; }
        QDialog QLabel#dialogTitle { font-size: 16px; }
        QFrame#card { background: %2; border: 0; border-radius: @control; }
        QDialog QLineEdit, QDialog QSpinBox { background: %1; color: %3; border: 1px solid transparent;
            border-radius: @item; padding: 5px 10px; font-size: 12px; min-height: 18px;
            selection-background-color: %5; selection-color: #21183d; }
        QDialog QSpinBox { padding: 0 6px; }
        QDialog QLineEdit:focus, QDialog QSpinBox:focus { border-color: %5; }
        QDialog QToolButton { background: %1; border-radius: @item; }
        QDialog QToolButton:hover, QDialog QToolButton:pressed { background: %6; }
        QDialog QPushButton { background: %2; color: %3; border: 2px solid transparent; border-radius: @control;
            padding: 7px 16px; font-size: 13px; font-weight: 600; min-height: 16px; }
        QDialog QPushButton:hover { background: %6; }
        QDialog QPushButton:focus { border-color: %5; }
        QDialog QPushButton#primary { background: %5; color: #21183d; }
        QDialog QPushButton#primary:focus { border-color: %3; }
        QDialog QPushButton#destructive { background: #ff7b8e; color: #21183d; }
        QMessageBox QLabel { font-size: 13px; padding: 6px; }
        QToolTip { background: %6; color: %3; border: 1px solid %7; border-radius: @item;
                   padding: 0 5px; font-size: 12px; }
)").arg(panel, surface, text, muted, accent, hover, border);
    const std::pair<const char *, int> shapes[] = {
        {"@window", WindowMetrics::RadiusWindow}, {"@menu", WindowMetrics::RadiusMenu},
        {"@card", WindowMetrics::RadiusCard}, {"@control", WindowMetrics::RadiusControl},
        {"@item", WindowMetrics::RadiusMenuItem},
    };
    for (const auto &[name, radius] : shapes)
        style.replace(QLatin1String(name), QStringLiteral("%1px").arg(radius));
    const QColor veil(text);
    for (const int percent : {10, 15, 30})
        style.replace(QStringLiteral("@veil%1").arg(percent), QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(veil.red()).arg(veil.green()).arg(veil.blue()).arg(percent * 255 / 100));
    style.replace(QLatin1String("@hamburger"), QStringLiteral("%1px").arg(WindowMetrics::TitleMenuButtonRadius));
    setStyleSheet(style);

    const qreal ratio = devicePixelRatioF();
    m_titleIcon->setPixmap(tintedGlyph(QStringLiteral(":/nashi/icons/glyph-terminal.svg"),
        dark ? accentColor : accentColor.darker(200), WindowMetrics::TitleIconSize, ratio));
    updateMaximizeButton();
    const std::pair<const char *, const char *> buttons[] = {
        {"terminalMenu", "menu"}, {"minimize", "minimize"}, {"close", "close"},
    };
    for (const auto &[name, glyph] : buttons) {
        auto *button = m_titleBar->findChild<QToolButton *>(QLatin1String(name));
        button->setIconSize(QSize(WindowMetrics::TitleGlyphSize, WindowMetrics::TitleGlyphSize));
        button->setIcon(QIcon(tintedGlyph(QStringLiteral(":/qt/qml/NashiKit/icons/window-%1.svg").arg(QLatin1String(glyph)),
            QColor(text), WindowMetrics::TitleGlyphSize, ratio)));
    }
    m_maximize->setIconSize(QSize(WindowMetrics::TitleGlyphSize, WindowMetrics::TitleGlyphSize));
    for (int i = 0; i < m_stack->count(); ++i)
        applyOutputColors(static_cast<TerminalPage *>(m_stack->widget(i)));
}
