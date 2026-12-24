#include "terminalwindow.h"

// Les onglets : en ouvrir, en changer, les fermer, et la cloche de ceux qu'on ne
// regarde pas

#include "outputview.h"
#include "ptysession.h"
#include "terminalmenu.h"
#include "terminalpage.h"
#include "terminalstyle.h"

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>

using TerminalStyle::restyle;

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
