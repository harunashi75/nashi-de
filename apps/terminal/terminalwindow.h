#pragma once

#include "thememanager.h"

#include <QMainWindow>

class QFrame;
class QLabel;
class QKeyEvent;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QToolButton;
class QTimer;
class QVBoxLayout;
class TerminalPage;

class TerminalWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit TerminalWindow(const QString &directory, const QString &argumentError);
    ~TerminalWindow() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private slots:
    void checkShortcut(QKeyEvent *event, bool &overrideShortcut);

private:
    bool filterOutputEvent(QWidget *widget, QEvent *event);
    void interrupt();
    void buildTitleBar(QWidget *parent);
    void buildCommandBar(QWidget *parent);
    void buildOutputPanel(QWidget *parent);
    void buildFooter(QWidget *parent);
    void addTab(const QString &directory);
    void newTab();
    void switchTab(TerminalPage *page);
    void removeTab(TerminalPage *page);
    void toggleMenu();
    void closeMenu();
    void submit();
    void browseHistory(int direction);
    void clearOutput();
    void refreshControls();
    void setBusy(bool busy);
    void updateMaximizeButton();
    void toggleMaximized();
    void applyProfile(TerminalPage *page);
    void applyTheme();
    Qt::Edges resizeEdges(const QPoint &position) const;

    ThemeManager m_theme;
    QWidget *m_surface = nullptr;
    QWidget *m_titleBar = nullptr;
    QToolButton *m_maximize = nullptr;
    QFrame *m_commandBar = nullptr;
    QLabel *m_prompt = nullptr;
    QLineEdit *m_command = nullptr;
    QPushButton *m_run = nullptr;
    QFrame *m_output = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_statusDot = nullptr;
    QPushButton *m_clear = nullptr;
    QLabel *m_message = nullptr;
    QLabel *m_sessionLabel = nullptr;
    QToolButton *m_menuButton = nullptr;
    QFrame *m_menu = nullptr;
    QVBoxLayout *m_menuItems = nullptr;
    QTimer *m_poll = nullptr;
    TerminalPage *m_current = nullptr;
    bool m_busy = false;
    bool m_terminalAvailable = true;
    int m_nextTab = 1;
};
