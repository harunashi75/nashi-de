#pragma once

#include "thememanager.h"

#include <QMainWindow>

class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QShortcut;
class QStackedWidget;
class QTabBar;
class QToolButton;
class QTimer;
class QVBoxLayout;
class TerminalPage;

class TerminalWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit TerminalWindow(const QString &directory, const QString &argumentError, const QString &command = {});
    ~TerminalWindow() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void buildTitleBar(QWidget *parent);
    void buildTabBar(QWidget *parent, QVBoxLayout *layout);
    void buildSearchBar(QWidget *parent, QVBoxLayout *layout);
    void buildOutputPanel(QWidget *parent);
    void buildFooter(QWidget *parent);
    void addTab(const QString &directory, const QString &command = {});
    void newTab();
    void switchTab(TerminalPage *page);
    void removeTab(TerminalPage *page);
    void requestCloseTab(TerminalPage *page);
    void closeForegroundProcess();
    bool confirmTermination(const QString &message, const QString &action);
    void selectTab(int offset);
    void updateTabLabel(TerminalPage *page);
    void notifyBell(TerminalPage *page);
    void showSearch();
    void hideSearch();
    void findOutput(bool backwards, bool restart = false);
    void showSettings();
    void applyViewSettings(TerminalPage *page);
    void zoom(int step);
    void addZoomRow();
    void toggleMenu();
    void showContextMenu(const QPoint &globalPosition);
    void clearMenu();
    QPushButton *addMenuItem(const QString &label);
    void addMenuSeparator();
    void openMenu(const QPoint &anchor);
    void closeMenu();
    void focusInput();
    void clearOutput();
    void refreshControls();
    void setBusy(bool busy);
    void updateMaximizeButton();
    void toggleMaximized();
    void applyOutputColors(TerminalPage *page);
    QString accentName() const;
    void applyTheme();
    Qt::Edges resizeEdges(const QPoint &position) const;

    ThemeManager m_theme;
    // Cachés quand Spatial dispose les fenêtres
    void updateWindowButtons();
    QWidget *m_surface = nullptr;
    QWidget *m_titleBar = nullptr;
    QLabel *m_titleIcon = nullptr;
    QWidget *m_content = nullptr;
    QToolButton *m_maximize = nullptr;
    QWidget *m_tabRow = nullptr;
    QFrame *m_output = nullptr;
    QTabBar *m_tabs = nullptr;
    QWidget *m_searchBar = nullptr;
    QLineEdit *m_search = nullptr;
    QLabel *m_searchStatus = nullptr;
    QShortcut *m_findNext = nullptr;
    QShortcut *m_findPrevious = nullptr;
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
    QString m_shell;
    int m_fontSize = 13;
    int m_zoom = 0;
    QString m_fontFamily;
    int m_lineSpacing = 2;
    int m_cursorStyle = 0;
    bool m_cursorBlink = false;
    bool m_copyOnSelect = false;
    bool m_middlePaste = true;
    int m_historyLimit = 10000;
    bool m_notifications = true;
    bool m_shellFailed = false;
    bool m_confirmingClose = false;
    bool m_closing = false;
    int m_nextTab = 1;
};
