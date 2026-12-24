#pragma once

#include <QAbstractScrollArea>
#include <QColor>
#include <QUrl>

#include <deque>
#include <vector>
#include <vterm.h>

class QInputEvent;
class QTimer;

class OutputView final : public QAbstractScrollArea
{
    Q_OBJECT

public:
    explicit OutputView(QWidget *parent = nullptr);
    ~OutputView() override;

    void setColors(bool dark, const QColor &accent);
    void feed(const QByteArray &bytes);
    void clearHistory();
    void setFontSize(int pixels);
    void setFontFamily(const QString &family);
    void setLineSpacing(int pixels);
    // 0 = suit le programme, 1 = bloc, 2 = souligné, 3 = barre
    void setCursorStyle(int style);
    void setCursorBlink(bool blink);
    void setCopyOnSelect(bool enabled) { m_copyOnSelect = enabled; }
    void setMiddleClickPaste(bool enabled) { m_middlePaste = enabled; }
    void setHistoryLimit(int lines);
    bool findText(const QString &text, bool backwards, bool restart = false);
    void clearSearch();
    void sendKey(QKeyEvent *event);
    void sendText(const QString &text);
    void sendEnter();
    bool hasSelection() const { return m_anchor != m_selectionEnd; }
    void copySelection() const;
    void paste();
    void selectAll();
    bool alternateScreen() const { return m_alternate; }
    QSize gridSize() const { return {m_columns, m_rows}; }

signals:
    void input(const QByteArray &bytes);
    void sizeChanged(int columns, int rows);
    void alternateScreenChanged();
    void bell();
    void zoomRequested(int step);
    void linkActivated(const QUrl &url);
    void contextMenuRequested(const QPoint &globalPosition);

protected:
    bool event(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    struct HistoryLine {
        std::vector<VTermScreenCell> cells;
        bool continued = false;   // la ligne suivante en est la suite
    };

    int historySize() const;
    void resizePrimary(int rows, int columns);
    void resizeBehindAlternate(int rows, int columns);
    void reflowHistory(int columns);
    void resizeGrid();
    void syncScrollBar();
    void trimHistory();
    QString rowText(int row, QList<int> &columns) const;
    QUrl linkAt(const QPoint &cell) const;
    void scrollToBottom();
    void updateMetrics();
    int effectiveCursorShape() const;
    QColor color(VTermColor value) const;
    VTermScreenCell cellAt(int row, int column) const;
    QPoint cellPosition(const QPointF &point) const;
    bool selected(int row, int column) const;
    bool reportMouse(const QInputEvent *event) const;

    VTerm *m_terminal;
    VTermScreen *m_screen;
    VTermState *m_state;
    int m_columns = 80;
    int m_rows = 24;
    int m_cellWidth = 1;
    int m_cellHeight = 1;
    int m_baseline = 1;
    int m_scrollRow = 0;
    int m_historyLimit = 10000;
    int m_wheelDelta = 0;
    int m_mouseMode = VTERM_PROP_MOUSE_NONE;
    int m_mouseButton = 0;
    int m_cursorShape = VTERM_PROP_CURSORSHAPE_BLOCK;
    QString m_fontFamily;
    int m_fontSize = 13;
    int m_lineSpacing = 2;
    int m_cursorStyle = 0;
    bool m_cursorBlink = false;
    bool m_blinkOn = true;
    bool m_copyOnSelect = false;
    bool m_middlePaste = true;
    QTimer *m_blinkTimer = nullptr;
    bool m_alternate = false;
    bool m_alternateChanged = false;
    bool m_cursorVisible = true;
    bool m_selecting = false;
    QPoint m_anchor;
    QPoint m_selectionEnd;
    QRect m_searchMatch;
    QColor m_foreground;
    QColor m_background;
    QColor m_accent;
    std::deque<HistoryLine> m_history;
    // Pendant un changement de taille : suites des lignes de l'écran, lignes déjà
    // parties dans l'historique et lignes que libvterm peut y reprendre.
    bool m_resizing = false;
    std::vector<bool> m_continuations;
    size_t m_pushed = 0;
    int m_popAllowed = 0;
    int m_pushColumns = 0;
    QByteArray m_tail;   // fin de ce que le programme a envoyé
    VTermLineInfo *m_primaryLines = nullptr;
};
