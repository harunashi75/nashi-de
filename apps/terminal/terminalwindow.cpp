#include "terminalwindow.h"

#include "intents.h"

#include "outputview.h"
#include "ptysession.h"
#include "settingsdialog.h"
#include "terminalpage.h"
#include "terminalmenu.h"
#include "terminalstyle.h"
#include "windowmetrics.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDialog>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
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
}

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
    const QString soft = dark ? QStringLiteral("#9d9b95") : QStringLiteral("#5c5a55");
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
