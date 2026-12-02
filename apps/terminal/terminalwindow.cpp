#include "terminalwindow.h"

#include <KActionCollection>
#include <KParts/PartLoader>
#include <KParts/ReadOnlyPart>
#include <kde_terminal_interface.h>

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <QWheelEvent>

namespace {
const QString TerminalPart = QStringLiteral("kf6/parts/konsolepart");
const auto NewTab = QKeySequence(QStringLiteral("Ctrl+Shift+T"));
const auto CloseTab = QKeySequence(QStringLiteral("Ctrl+Shift+W"));
const auto FocusCommand = QKeySequence(QStringLiteral("Ctrl+Shift+L"));
const auto Interrupt = QKeySequence(QStringLiteral("Ctrl+C"));
const auto CopyOutput = QKeySequence(QStringLiteral("Ctrl+Shift+C"));
constexpr int MaxHistory = 500;
constexpr int ResizeMargin = 6;

void restyle(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

QAction *terminalAction(KParts::ReadOnlyPart *part, const QString &name)
{
    if (auto *action = part->actionCollection()->action(name))
        return action;

    // Konsole ajoute les actions de la vue active en tant que client XMLGUI.
    for (auto *client : part->childClients()) {
        if (auto *action = client->actionCollection()->action(name))
            return action;
    }
    return nullptr;
}
}

class TerminalPage final : public QWidget
{
public:
    using QWidget::QWidget;

    TerminalInterface *terminal() const
    {
        return qobject_cast<TerminalInterface *>(part.data());
    }

    QPointer<KParts::ReadOnlyPart> part;
    QString title;
    QString directory;
    QStringList history;
    QString draft;
    QString historyDraft;
    qsizetype historyPosition = 0;
    QElapsedTimer lastSubmission;
};

TerminalWindow::TerminalWindow(const QString &directory, const QString &argumentError)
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

    auto *layout = new QVBoxLayout(m_surface);
    layout->setContentsMargins(8, 6, 8, 8);
    layout->setSpacing(10);
    buildTitleBar(m_surface);
    layout->addWidget(m_titleBar);
    buildCommandBar(m_surface);
    layout->addWidget(m_commandBar);

    m_message = new QLabel(argumentError, m_surface);
    m_message->setObjectName(QStringLiteral("message"));
    m_message->setTextFormat(Qt::PlainText);
    m_message->setWordWrap(true);
    m_message->setVisible(!argumentError.isEmpty());
    layout->addWidget(m_message);

    buildOutputPanel(m_surface);
    layout->addWidget(m_output, 1);
    auto *footer = new QWidget(m_surface);
    buildFooter(footer);
    layout->addWidget(footer);

    new QShortcut(NewTab, this, [this] { newTab(); });
    new QShortcut(CloseTab, this, [this] { removeTab(m_current); });
    new QShortcut(FocusCommand, this, [this] { m_command->setFocus(); });
    new QShortcut(QKeySequence(Qt::ALT | Qt::Key_F10), this, [this] { toggleMaximized(); });

    m_poll = new QTimer(this);
    m_poll->setInterval(160);
    connect(m_poll, &QTimer::timeout, this, &TerminalWindow::refreshControls);
    connect(&m_theme, &ThemeManager::darkChanged, this, &TerminalWindow::applyTheme);
    connect(&m_theme, &ThemeManager::paletteChanged, this, &TerminalWindow::applyTheme);
    applyTheme();
    addTab(directory);
    m_poll->start();
    qApp->installEventFilter(this);
}

TerminalWindow::~TerminalWindow()
{
    qApp->removeEventFilter(this);
    for (int i = 0; i < m_stack->count(); ++i) {
        const auto *page = static_cast<const TerminalPage *>(m_stack->widget(i));
        if (page->part)
            disconnect(page->part, nullptr, this, nullptr);
    }
}

void TerminalWindow::buildTitleBar(QWidget *parent)
{
    m_titleBar = new QWidget(parent);
    auto *row = new QHBoxLayout(m_titleBar);
    row->setContentsMargins(8, 7, 6, 6);
    row->setSpacing(8);

    auto *icon = new QLabel(m_titleBar);
    icon->setPixmap(windowIcon().pixmap(22));
    icon->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(icon);
    auto *title = new QLabel(windowTitle(), m_titleBar);
    title->setObjectName(QStringLiteral("title"));
    title->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(title);
    row->addStretch();

    const auto addButton = [this, row](const QString &glyph, const QString &label) {
        auto *button = new QToolButton(m_titleBar);
        button->setText(glyph);
        button->setToolTip(label);
        button->setAccessibleName(label);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(28, 28);
        row->addWidget(button);
        return button;
    };

    m_menuButton = addButton(QStringLiteral("≡"), QStringLiteral("Menu du terminal"));
    m_menuButton->setObjectName(QStringLiteral("terminalMenu"));
    m_menuButton->setCheckable(true);
    connect(m_menuButton, &QToolButton::clicked, this, &TerminalWindow::toggleMenu);

    m_menu = new QFrame(parent);
    m_menu->setObjectName(QStringLiteral("terminalMenuPanel"));
    m_menu->setFixedWidth(222);
    m_menu->hide();
    auto *menuLayout = new QVBoxLayout(m_menu);
    menuLayout->setContentsMargins(8, 8, 8, 8);
    auto *scroll = new QScrollArea(m_menu);
    scroll->setObjectName(QStringLiteral("menuScroll"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *menuContent = new QWidget(scroll);
    menuContent->setObjectName(QStringLiteral("menuContent"));
    m_menuItems = new QVBoxLayout(menuContent);
    m_menuItems->setContentsMargins(0, 0, 0, 0);
    m_menuItems->setSpacing(4);
    scroll->setWidget(menuContent);
    menuLayout->addWidget(scroll);

    auto *minimize = addButton(QStringLiteral("−"), QStringLiteral("Réduire"));
    m_maximize = addButton(QStringLiteral("□"), QStringLiteral("Agrandir"));
    auto *close = addButton(QStringLiteral("×"), QStringLiteral("Fermer"));
    close->setObjectName(QStringLiteral("close"));
    connect(minimize, &QToolButton::clicked, this, &QWidget::showMinimized);
    connect(m_maximize, &QToolButton::clicked, this, &TerminalWindow::toggleMaximized);
    connect(close, &QToolButton::clicked, this, &QWidget::close);
}

void TerminalWindow::buildCommandBar(QWidget *parent)
{
    m_commandBar = new QFrame(parent);
    m_commandBar->setObjectName(QStringLiteral("commandBar"));
    auto *row = new QHBoxLayout(m_commandBar);
    row->setContentsMargins(14, 7, 8, 7);
    row->setSpacing(10);

    m_prompt = new QLabel(m_commandBar);
    m_prompt->setObjectName(QStringLiteral("prompt"));
    m_prompt->setTextFormat(Qt::PlainText);
    m_prompt->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    row->addWidget(m_prompt);

    m_command = new QLineEdit(m_commandBar);
    m_command->setObjectName(QStringLiteral("command"));
    m_command->setPlaceholderText(QStringLiteral("Saisir une commande…"));
    m_command->setAccessibleName(QStringLiteral("Commande"));
    m_command->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    row->addWidget(m_command, 1);

    m_run = new QPushButton(QStringLiteral("→"), m_commandBar);
    m_run->setObjectName(QStringLiteral("run"));
    m_run->setAccessibleName(QStringLiteral("Exécuter la commande"));
    m_run->setToolTip(QStringLiteral("Exécuter (Entrée)"));
    m_run->setCursor(Qt::PointingHandCursor);
    m_run->setFixedSize(36, 36);
    row->addWidget(m_run);

    connect(m_run, &QPushButton::clicked, this, &TerminalWindow::submit);
    connect(m_command, &QLineEdit::returnPressed, this, &TerminalWindow::submit);
    connect(m_command, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_run->setEnabled(m_current && m_current->terminal() && !m_busy && !text.trimmed().isEmpty());
    });
}

void TerminalWindow::buildOutputPanel(QWidget *parent)
{
    m_output = new QFrame(parent);
    m_output->setObjectName(QStringLiteral("outputPanel"));
    auto *column = new QVBoxLayout(m_output);
    column->setContentsMargins(14, 10, 14, 10);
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
    m_clear->setToolTip(QStringLiteral("Effacer la sortie de cet onglet"));
    m_clear->setCursor(Qt::PointingHandCursor);
    header->addWidget(m_clear);
    column->addLayout(header);

    m_stack = new QStackedWidget(m_output);
    m_stack->setAccessibleName(QStringLiteral("Résultats du terminal"));
    m_stack->setAccessibleDescription(QStringLiteral("Zone de résultats en lecture seule. Ctrl+C copie la sélection."));
    column->addWidget(m_stack, 1);
    connect(m_clear, &QPushButton::clicked, this, &TerminalWindow::clearOutput);
}

void TerminalWindow::buildFooter(QWidget *parent)
{
    auto *row = new QHBoxLayout(parent);
    row->setContentsMargins(5, 0, 5, 0);
    row->setSpacing(8);

    m_sessionLabel = new QLabel(parent);
    m_sessionLabel->setObjectName(QStringLiteral("footer"));
    row->addWidget(m_sessionLabel, 1);

    auto *keys = new QLabel(QStringLiteral("↑ ↓ Historique · Ctrl+C Arrêt"), parent);
    keys->setObjectName(QStringLiteral("footer"));
    row->addWidget(keys);
}

bool TerminalWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (m_menu->isVisible()) {
        if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
            closeMenu();
            m_command->setFocus();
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

    if (auto *widget = qobject_cast<QWidget *>(watched); widget && filterOutputEvent(widget, event))
        return true;

    if (watched == m_command) {
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
            m_commandBar->setProperty("focused", event->type() == QEvent::FocusIn);
            restyle(m_commandBar);
        } else if (m_current && event->type() == QEvent::KeyPress) {
            const auto *key = static_cast<QKeyEvent *>(event);
            if (key->modifiers() == Qt::NoModifier && (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down)) {
                browseHistory(key->key() == Qt::Key_Up ? -1 : 1);
                return true;
            }
            if (QKeySequence(key->keyCombination()) == Interrupt && !m_command->hasSelectedText()) {
                interrupt();
                return true;
            }
        }
    } else if (watched == m_titleBar) {
        if (event->type() == QEvent::MouseButtonDblClick
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            toggleMaximized();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton
            && windowHandle() && windowHandle()->startSystemMove())
            return true;
    } else if (watched == m_surface) {
        if (event->type() == QEvent::MouseMove) {
            const auto edges = resizeEdges(static_cast<QMouseEvent *>(event)->position().toPoint());
            const bool horizontal = edges.testAnyFlags(Qt::LeftEdge | Qt::RightEdge);
            const bool vertical = edges.testAnyFlags(Qt::TopEdge | Qt::BottomEdge);
            if (horizontal && vertical) {
                const bool forward = edges == (Qt::TopEdge | Qt::RightEdge) || edges == (Qt::BottomEdge | Qt::LeftEdge);
                m_surface->setCursor(forward ? Qt::SizeBDiagCursor : Qt::SizeFDiagCursor);
            } else if (horizontal || vertical) {
                m_surface->setCursor(horizontal ? Qt::SizeHorCursor : Qt::SizeVerCursor);
            } else {
                m_surface->unsetCursor();
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            const auto edges = resizeEdges(mouse->position().toPoint());
            if (mouse->button() == Qt::LeftButton && edges && windowHandle() && windowHandle()->startSystemResize(edges))
                return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

bool TerminalWindow::filterOutputEvent(QWidget *widget, QEvent *event)
{
    if (!m_current || !m_current->part)
        return false;

    auto *part = m_current->part.data();
    auto *view = part->widget();
    if (!view || (widget != view && !view->isAncestorOf(widget)))
        return false;

    switch (event->type()) {
    case QEvent::ShortcutOverride: {
        const auto *key = static_cast<QKeyEvent *>(event);
        const QKeySequence sequence(key->keyCombination());
        if (sequence == NewTab || sequence == CloseTab || sequence == FocusCommand)
            return false;
        event->accept();
        return true;
    }
    case QEvent::KeyPress: {
        const auto *key = static_cast<QKeyEvent *>(event);
        const QKeySequence sequence(key->keyCombination());
        if (key->matches(QKeySequence::Copy) || sequence == CopyOutput || sequence == Interrupt) {
            if (auto *copy = terminalAction(part, QStringLiteral("edit_copy")); copy && copy->isEnabled())
                copy->trigger();
            else if (sequence == Interrupt && m_busy)
                interrupt();
        } else if (key->matches(QKeySequence::SelectAll)) {
            if (auto *select = terminalAction(part, QStringLiteral("select-all")); select && select->isEnabled())
                select->trigger();
        } else if (key->modifiers() == Qt::NoModifier) {
            if (auto *scroll = view->findChild<QScrollBar *>(); scroll && scroll->orientation() == Qt::Vertical) {
                switch (key->key()) {
                case Qt::Key_PageUp: scroll->triggerAction(QAbstractSlider::SliderPageStepSub); break;
                case Qt::Key_PageDown: scroll->triggerAction(QAbstractSlider::SliderPageStepAdd); break;
                case Qt::Key_Home: scroll->triggerAction(QAbstractSlider::SliderToMinimum); break;
                case Qt::Key_End: scroll->triggerAction(QAbstractSlider::SliderToMaximum); break;
                default: break;
                }
            }
        }
        return true;
    }
    case QEvent::Wheel: {
        const auto *wheel = static_cast<QWheelEvent *>(event);
        if (auto *scroll = view->findChild<QScrollBar *>(); scroll && scroll->orientation() == Qt::Vertical) {
            const int pixels = wheel->pixelDelta().y();
            const int lines = pixels ? pixels / 12 : wheel->angleDelta().y() / 40;
            scroll->setValue(scroll->value() - lines);
        }
        return true;
    }
    case QEvent::FocusIn:
        widget->setAttribute(Qt::WA_InputMethodEnabled, false);
        return false;
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
        // Le clic gauche est conservé pour sélectionner la sortie avec la souris.
        return static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton;
    case QEvent::KeyRelease:
    case QEvent::InputMethod:
    case QEvent::ContextMenu:
    case QEvent::DragEnter:
    case QEvent::DragMove:
    case QEvent::Drop:
        return true;
    default:
        return false;
    }
}

void TerminalWindow::interrupt()
{
    if (m_current) {
        if (auto *terminal = m_current->terminal())
            terminal->sendInput(QString(QChar(0x03)));
        refreshControls();
    }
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

void TerminalWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && m_maximize)
        updateMaximizeButton();
}

void TerminalWindow::updateMaximizeButton()
{
    const bool maximized = isMaximized();
    const auto label = maximized ? QStringLiteral("Restaurer") : QStringLiteral("Agrandir");
    m_maximize->setText(maximized ? QStringLiteral("❐") : QStringLiteral("□"));
    m_maximize->setToolTip(label);
    m_maximize->setAccessibleName(label);
    m_surface->setProperty("maximized", maximized);
    restyle(m_surface);
}

void TerminalWindow::toggleMaximized()
{
    if (isMaximized())
        showNormal();
    else
        showMaximized();
}

void TerminalWindow::checkShortcut(QKeyEvent *event, bool &overrideShortcut)
{
    const QKeySequence sequence(event->keyCombination());
    if (sequence == NewTab || sequence == CloseTab || sequence == FocusCommand)
        overrideShortcut = false;
}

void TerminalWindow::addTab(const QString &directory)
{
    auto *page = new TerminalPage(m_stack);
    const auto result = KParts::PartLoader::instantiatePart<KParts::ReadOnlyPart>(
        KPluginMetaData(TerminalPart), page, page);
    page->part = result.plugin;
    auto *terminal = page->terminal();
    if (!terminal || !page->part->widget()) {
        delete page;
        m_terminalAvailable = false;
        m_message->setText(QStringLiteral("Le composant Konsole est requis pour ouvrir une session. Installez Konsole puis relancez Nashi Terminal."));
        m_message->show();
        refreshControls();
        if (!result.errorString.isEmpty())
            qWarning("%s", qPrintable(result.errorString));
        return;
    }

    page->title = QStringLiteral("Terminal %1").arg(m_nextTab++);
    page->directory = directory;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(page->part->widget());
    m_stack->addWidget(page);

    connect(page->part, &QObject::destroyed, this, [this, page] {
        if (m_stack->indexOf(page) >= 0)
            removeTab(page);
    });
    connect(page->part, SIGNAL(overrideShortcut(QKeyEvent*,bool&)), this, SLOT(checkShortcut(QKeyEvent*,bool&)));

    applyProfile(page);
    // Konsole développe les variables du chemin. La valeur de cette variable
    // dédiée conserve les dollars littéraux du nom du dossier.
    constexpr auto workdirVariable = "NASHI_TERMINAL_WORKDIR";
    const QByteArray previousWorkdir = qgetenv(workdirVariable);
    qputenv(workdirVariable, QFile::encodeName(directory));
    terminal->showShellInDir(QStringLiteral("$NASHI_TERMINAL_WORKDIR"));
    if (previousWorkdir.isNull())
        qunsetenv(workdirVariable);
    else
        qputenv(workdirVariable, previousWorkdir);
    switchTab(page);
}

void TerminalWindow::newTab()
{
    if (!m_terminalAvailable)
        return;
    const auto *page = m_current;
    auto *terminal = page ? page->terminal() : nullptr;
    const QString path = terminal ? terminal->currentWorkingDirectory() : QString();
    addTab(QFileInfo(path).isDir() ? path : QDir::homePath());
}

void TerminalWindow::switchTab(TerminalPage *page)
{
    closeMenu();
    if (m_current)
        m_current->draft = m_command->text();
    m_current = page;

    if (page)
        m_stack->setCurrentWidget(page);
    m_command->setText(page ? page->draft : QString());
    refreshControls();
    m_command->setFocus();
}

void TerminalWindow::removeTab(TerminalPage *page)
{
    if (!page)
        return;
    const int index = m_stack->indexOf(page);
    if (page->part)
        disconnect(page->part, nullptr, this, nullptr);
    m_stack->removeWidget(page);
    if (page == m_current) {
        m_current = nullptr;
        switchTab(static_cast<TerminalPage *>(m_stack->widget(qMin(index, m_stack->count() - 1))));
    }
    page->deleteLater();
    if (m_stack->count() == 0)
        close();
}

void TerminalWindow::toggleMenu()
{
    if (m_menu->isVisible()) {
        closeMenu();
        m_command->setFocus();
        return;
    }

    while (auto *item = m_menuItems->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    const auto addButton = [this](const QString &label) {
        auto *button = new QPushButton(label, m_menuItems->parentWidget());
        button->setCursor(Qt::PointingHandCursor);
        button->setObjectName(QStringLiteral("menuItem"));
        m_menuItems->addWidget(button);
        return button;
    };

    auto *create = addButton(QStringLiteral("＋ Nouvel onglet"));
    create->setToolTip(NewTab.toString(QKeySequence::NativeText));
    create->setEnabled(m_terminalAvailable);
    connect(create, &QPushButton::clicked, this, [this] {
        closeMenu();
        newTab();
    });
    auto *closeTab = addButton(QStringLiteral("Fermer l’onglet"));
    closeTab->setToolTip(CloseTab.toString(QKeySequence::NativeText));
    closeTab->setEnabled(m_current != nullptr);
    connect(closeTab, &QPushButton::clicked, this, [this] {
        closeMenu();
        removeTab(m_current);
    });

    for (int i = 0; i < m_stack->count(); ++i) {
        auto *page = static_cast<TerminalPage *>(m_stack->widget(i));
        QPointer<TerminalPage> tab(page);
        auto *button = addButton(page->title);
        button->setCheckable(true);
        button->setChecked(page == m_current);
        connect(button, &QPushButton::clicked, this, [this, tab] {
            closeMenu();
            if (tab && m_stack->indexOf(tab) != -1)
                switchTab(tab);
        });
    }
    m_menuItems->addStretch();

    const int top = m_titleBar->geometry().bottom() + 3;
    m_menu->resize(m_menu->width(), qMin(m_menuItems->sizeHint().height() + 16, height() - top - 8));
    m_menu->move(width() - m_menu->width() - 12, top);
    m_menu->show();
    m_menu->raise();
    create->setFocus();
}

void TerminalWindow::closeMenu()
{
    m_menu->hide();
    m_menuButton->setChecked(false);
}

void TerminalWindow::submit()
{
    refreshControls();
    const QString command = m_command->text();
    if (!m_current || m_busy || command.trimmed().isEmpty())
        return;
    auto *terminal = m_current->terminal();
    if (!terminal || terminal->terminalProcessId() <= 0)
        return;

    // Les caractères de contrôle d’un collage ne doivent pas envoyer
    // d’autres lignes ou des touches au PTY via la barre de commande.
    for (QChar character : command) {
        if (character.category() == QChar::Other_Control && character != QLatin1Char('\t'))
            return;
    }

    if (m_current->history.isEmpty() || m_current->history.last() != command) {
        m_current->history.append(command);
        if (m_current->history.size() > MaxHistory)
            m_current->history.removeFirst();
    }
    m_current->historyPosition = m_current->history.size();
    m_current->historyDraft.clear();
    m_command->clear();
    m_command->setFocus();
    terminal->sendInput(command + QLatin1Char('\n'));
    m_current->lastSubmission.restart();
    refreshControls();
}

void TerminalWindow::browseHistory(int direction)
{
    auto *page = m_current;
    if (!page || page->history.isEmpty())
        return;
    const auto end = page->history.size();
    if (page->historyPosition == end)
        page->historyDraft = m_command->text();
    page->historyPosition = qBound<qsizetype>(0, page->historyPosition + direction, end);
    m_command->setText(page->historyPosition == end ? page->historyDraft : page->history.at(page->historyPosition));
}

void TerminalWindow::clearOutput()
{
    if (!m_current || !m_current->part)
        return;
    if (auto *action = terminalAction(m_current->part, QStringLiteral("clear-history-and-reset")); action && action->isEnabled())
        action->trigger();
    m_command->setFocus();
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
    auto *terminal = m_current ? m_current->terminal() : nullptr;
    const bool running = terminal && terminal->terminalProcessId() > 0;
    const bool busy = running && (terminal->foregroundProcessId() > 0
        || (m_current->lastSubmission.isValid() && m_current->lastSubmission.elapsed() < 180));
    setBusy(busy);

    const QString status = !terminal ? QStringLiteral("Session indisponible")
        : !running ? QStringLiteral("Session locale · Démarrage…")
        : busy ? QStringLiteral("Session locale · Commande en cours")
        : QStringLiteral("Session locale · Prêt");
    if (m_status->text() != status)
        m_status->setText(status);

    m_command->setEnabled(terminal != nullptr);
    m_run->setEnabled(running && !busy && !m_command->text().trimmed().isEmpty());
    auto *part = m_current ? m_current->part.data() : nullptr;
    auto *action = part ? terminalAction(part, QStringLiteral("clear-history-and-reset")) : nullptr;
    m_clear->setEnabled(running && !busy && action && action->isEnabled());

    if (!m_current)
        return;
    const QString currentDirectory = running && !busy ? terminal->currentWorkingDirectory() : QString();
    if (!currentDirectory.isEmpty())
        m_current->directory = currentDirectory;
    const QString dir = m_current->directory;
    const QString basename = dir == QDir::homePath() ? QStringLiteral("~")
        : dir == QDir::rootPath() ? dir : QFileInfo(dir).fileName();
    const QString path = basename.size() > 16 ? basename.left(15) + QChar(0x2026) : basename;
    const QString user = qEnvironmentVariable("USER", QStringLiteral("user"));
    const QString prompt = QStringLiteral("%1@nashi %2 $").arg(user.left(16), path);
    if (m_prompt->text() != prompt) {
        m_prompt->setText(prompt);
        m_prompt->setToolTip(dir);
    }
    const QString footer = m_current->title + QStringLiteral(" · Nashi Shell");
    if (m_sessionLabel->text() != footer)
        m_sessionLabel->setText(footer);
}

void TerminalWindow::applyProfile(TerminalPage *page)
{
    auto *terminal = page->terminal();
    if (!terminal)
        return;

    const QString profile = m_theme.dark() ? QStringLiteral("Nashi Sombre") : QStringLiteral("Nashi Clair");
    if (terminal->currentProfileName() != profile && terminal->availableProfiles().contains(profile))
        terminal->setCurrentProfile(profile);

    // Garde la sélection de texte même avec un ancien profil déjà installé.
    if (auto *tracking = terminalAction(page->part, QStringLiteral("allow-mouse-tracking")))
        tracking->setChecked(false);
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
    const QString accent = QHash<QString, QString> {
        { QStringLiteral("lilac"), QStringLiteral("#b7a8ff") },
        { QStringLiteral("mint"), QStringLiteral("#9bd8c3") },
        { QStringLiteral("rose"), QStringLiteral("#ffb5c7") },
        { QStringLiteral("sky"), QStringLiteral("#a8d2ff") },
        { QStringLiteral("sun"), QStringLiteral("#f6d08b") },
    }.value(m_theme.palette(), QStringLiteral("#b7a8ff"));
    const QColor accentColor(accent);
    const QString prompt = dark ? accent : accentColor.darker(185).name();
    const QString disabledAccent = QStringLiteral("rgba(%1, %2, %3, 105)")
        .arg(accentColor.red()).arg(accentColor.green()).arg(accentColor.blue());

    setStyleSheet(QStringLiteral(R"(
        QWidget#surface { background: %1; border: 1px solid %7; border-radius: 26px; }
        QWidget#surface[maximized="true"] { border: 0; border-radius: 0; }
        QLabel { color: %3; }
        QLabel#title { font-size: 14px; font-weight: 700; }
        QLabel#message, QLabel#status { color: %4; font-size: 12px; }
        QLabel#footer { color: %4; font-size: 11px; }
        QLabel#prompt { color: %8; font-size: 13px; font-weight: 600; }
        QLabel#statusDot { background: #8bcba4; border-radius: 3px; }
        QLabel#statusDot[busy="true"] { background: %5; }
        QFrame#commandBar, QFrame#outputPanel { background: %2; border: 1px solid transparent; border-radius: 22px; }
        QFrame#commandBar[focused="true"] { border-color: %5; }
        QLineEdit#command { background: transparent; border: 0; color: %3; placeholder-text-color: %4;
                            selection-background-color: %5; selection-color: #21183d; font-size: 14px; }
        QPushButton#run { background: %5; color: #21183d; border: 0; border-radius: 15px; font-size: 22px; }
        QPushButton#run:focus { border: 2px solid %8; }
        QPushButton#run:disabled { background: %9; color: %4; }
        QPushButton#clear { background: %1; color: %3; border: 1px solid transparent; border-radius: 11px;
                            padding: 5px 11px; font-size: 12px; }
        QPushButton#clear:hover { background: %6; }
        QPushButton#clear:focus { border-color: %5; }
        QPushButton#clear:disabled { color: %4; }
        QToolButton { background: %2; color: %3; border: 1px solid transparent; border-radius: 14px; font-size: 16px; }
        QToolButton:hover, QToolButton:pressed { background: %6; }
        QToolButton:focus { border-color: %5; }
        QToolButton:checked { background: %5; color: #21183d; }
        QToolButton#close:hover { background: #ffb5c7; color: #21183d; }
        QFrame#terminalMenuPanel { background: %1; border: 1px solid %7; border-radius: 20px; }
        QScrollArea#menuScroll, QWidget#menuContent { background: %1; border: 0; }
        QPushButton#menuItem { background: transparent; color: %3; border: 1px solid transparent; border-radius: 12px;
                               padding: 7px 10px; text-align: left; font-size: 13px; }
        QPushButton#menuItem:hover { background: %2; }
        QPushButton#menuItem:focus { border-color: %5; }
        QPushButton#menuItem:checked { background: %5; color: #21183d; }
        QPushButton#menuItem:disabled { color: %4; }
        QScrollBar:vertical { background: %2; width: 7px; margin: 2px; }
        QScrollBar::handle:vertical { background: %4; border-radius: 3px; min-height: 20px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
    )").arg(panel, surface, text, muted, accent, hover, border, prompt, disabledAccent));

    for (int i = 0; i < m_stack->count(); ++i)
        applyProfile(static_cast<TerminalPage *>(m_stack->widget(i)));
}
