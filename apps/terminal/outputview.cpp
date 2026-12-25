#include "outputview.h"

#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTimer>

#include <algorithm>
#include <iterator>
#include <utility>

namespace {
constexpr int Padding = 3;
constexpr uint32_t WideContinuation = static_cast<uint32_t>(-1);

VTermModifier modifiers(Qt::KeyboardModifiers keys)
{
    int result = VTERM_MOD_NONE;
    if (keys.testFlag(Qt::ShiftModifier))
        result |= VTERM_MOD_SHIFT;
    if (keys.testFlag(Qt::AltModifier))
        result |= VTERM_MOD_ALT;
    if (keys.testFlag(Qt::ControlModifier))
        result |= VTERM_MOD_CTRL;
    return static_cast<VTermModifier>(result);
}

VTermKey terminalKey(const QKeyEvent *event)
{
    const int key = event->key();
    if (event->modifiers().testFlag(Qt::KeypadModifier)) {
        if (key >= Qt::Key_0 && key <= Qt::Key_9)
            return static_cast<VTermKey>(VTERM_KEY_KP_0 + key - Qt::Key_0);
        switch (key) {
        case Qt::Key_Enter: return VTERM_KEY_KP_ENTER;
        case Qt::Key_Asterisk: return VTERM_KEY_KP_MULT;
        case Qt::Key_Plus: return VTERM_KEY_KP_PLUS;
        case Qt::Key_Comma: return VTERM_KEY_KP_COMMA;
        case Qt::Key_Minus: return VTERM_KEY_KP_MINUS;
        case Qt::Key_Period: return VTERM_KEY_KP_PERIOD;
        case Qt::Key_Slash: return VTERM_KEY_KP_DIVIDE;
        case Qt::Key_Equal: return VTERM_KEY_KP_EQUAL;
        default: break;
        }
    }
    if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
        return static_cast<VTermKey>(VTERM_KEY_FUNCTION(key - Qt::Key_F1 + 1));
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter: return VTERM_KEY_ENTER;
    case Qt::Key_Tab:
    case Qt::Key_Backtab: return VTERM_KEY_TAB;
    case Qt::Key_Backspace: return VTERM_KEY_BACKSPACE;
    case Qt::Key_Escape: return VTERM_KEY_ESCAPE;
    case Qt::Key_Left: return VTERM_KEY_LEFT;
    case Qt::Key_Right: return VTERM_KEY_RIGHT;
    case Qt::Key_Up: return VTERM_KEY_UP;
    case Qt::Key_Down: return VTERM_KEY_DOWN;
    case Qt::Key_Insert: return VTERM_KEY_INS;
    case Qt::Key_Delete: return VTERM_KEY_DEL;
    case Qt::Key_Home: return VTERM_KEY_HOME;
    case Qt::Key_End: return VTERM_KEY_END;
    case Qt::Key_PageUp: return VTERM_KEY_PAGEUP;
    case Qt::Key_PageDown: return VTERM_KEY_PAGEDOWN;
    default: return VTERM_KEY_NONE;
    }
}

int controlCharacter(const QKeyEvent *event)
{
    const int key = event->key();
    if (key >= Qt::Key_A && key <= Qt::Key_Z)
        return key - Qt::Key_A + 1;
    switch (key) {
    case Qt::Key_Space:
    case Qt::Key_At:
    case Qt::Key_2: return 0;
    case Qt::Key_BracketLeft:
    case Qt::Key_3: return 27;
    case Qt::Key_Backslash:
    case Qt::Key_4: return 28;
    case Qt::Key_BracketRight:
    case Qt::Key_5: return 29;
    case Qt::Key_AsciiCircum:
    case Qt::Key_6: return 30;
    case Qt::Key_Underscore:
    case Qt::Key_Slash:
    case Qt::Key_7: return 31;
    case Qt::Key_Question:
    case Qt::Key_8: return 127;
    default: return -1;
    }
}

QString cellText(const VTermScreenCell &cell)
{
    if (cell.chars[0] == WideContinuation)
        return {};
    if (!cell.chars[0] || cell.attrs.conceal)
        return QStringLiteral(" ");
    int length = 1;
    while (length < VTERM_MAX_CHARS_PER_CELL && cell.chars[length])
        ++length;
    char32_t characters[VTERM_MAX_CHARS_PER_CELL];
    std::copy_n(cell.chars, length, characters);
    return QString::fromUcs4(characters, length);
}

// Vrai pour « continuation » : la ligne est la suite de celle du dessus, trop longue.
VTermLineInfo *lineInfo(VTermState *state, int row)
{
    return const_cast<VTermLineInfo *>(vterm_state_get_lineinfo(state, row));
}

// Vrai si le programme a envoyé une séquence ou un caractère encore incomplet.
bool endsMidSequence(const QByteArray &tail)
{
    const qsizetype escape = tail.lastIndexOf('\x1b');
    if (escape >= 0) {
        const QByteArrayView rest = QByteArrayView(tail).sliced(escape + 1);
        if (rest.isEmpty())
            return true;
        const auto isFinal = [](char byte) { return byte >= 0x40 && byte <= 0x7e; };
        if (rest[0] == '[' && std::none_of(rest.begin() + 1, rest.end(), isFinal))
            return true;
        if (QByteArrayView("]P^_X").contains(rest[0]) && !rest.contains('\x07'))
            return true;
        if (rest[0] >= 0x20 && rest[0] <= 0x2f && rest.size() == 1)
            return true;
    }
    for (qsizetype back = 1; back <= qMin<qsizetype>(3, tail.size()); ++back) {
        const uchar byte = uchar(tail[tail.size() - back]);
        if (byte >= 0xc0)
            return back < (byte >= 0xf0 ? 4 : byte >= 0xe0 ? 3 : 2);
        if (byte < 0x80)
            break;
    }
    return false;
}

bool before(const QPoint &a, const QPoint &b)
{
    return std::pair(a.y(), a.x()) < std::pair(b.y(), b.x());
}
}

OutputView::OutputView(QWidget *parent)
    : QAbstractScrollArea(parent)
    , m_terminal(vterm_new(24, 80))
    , m_screen(vterm_obtain_screen(m_terminal))
    , m_state(vterm_obtain_state(m_terminal))
{
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_InputMethodEnabled);
    setInputMethodHints(Qt::ImhHiddenText | Qt::ImhSensitiveData | Qt::ImhNoPredictiveText);
    setAccessibleName(tr("Écran du terminal"));
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    viewport()->setAutoFillBackground(false);
    viewport()->setMouseTracking(true);
    viewport()->setCursor(Qt::IBeamCursor);

    static const VTermScreenCallbacks callbacks = {
        nullptr, nullptr,
        [](VTermPos, VTermPos, int visible, void *user) {
            static_cast<OutputView *>(user)->m_cursorVisible = visible;
            return 1;
        },
        [](VTermProp prop, VTermValue *value, void *user) {
            auto *view = static_cast<OutputView *>(user);
            switch (prop) {
            case VTERM_PROP_ALTSCREEN:
                if (view->m_alternate != bool(value->boolean)) {
                    // Encore l'écran quitté : ensuite, ses lignes ne sont plus accessibles.
                    VTermLineInfo *lines = lineInfo(view->m_state, 0);
                    view->m_primaryLines = value->boolean ? lines : nullptr;
                    // libvterm redimensionne aussi l'écran secondaire quand il est caché.
                    if (!value->boolean)
                        lines->continuation = 0;
                    view->m_alternate = value->boolean;
                    view->m_alternateChanged = true;
                    view->m_selecting = false;
                    view->m_anchor = view->m_selectionEnd = {};
                    view->m_mouseButton = 0;
                    view->m_searchMatch = {};
                }
                break;
            case VTERM_PROP_CURSORVISIBLE: view->m_cursorVisible = value->boolean; break;
            case VTERM_PROP_CURSORSHAPE: view->m_cursorShape = value->number; break;
            case VTERM_PROP_MOUSE:
                view->m_mouseMode = value->number;
                view->viewport()->setCursor(value->number ? Qt::ArrowCursor : Qt::IBeamCursor);
                break;
            default: break;
            }
            return 1;
        },
        [](void *user) {
            emit static_cast<OutputView *>(user)->bell();
            return 1;
        },
        nullptr,
        [](int columns, const VTermScreenCell *cells, void *user) {
            auto *view = static_cast<OutputView *>(user);
            // En défilant, la ligne suivante a déjà pris la première place.
            const bool continued = view->m_resizing
                ? ++view->m_pushed < view->m_continuations.size() && view->m_continuations[view->m_pushed]
                : lineInfo(view->m_state, 0)->continuation;
            if (view->m_historyLimit > 0) {
                const int width = view->m_resizing ? qMin(columns, view->m_pushColumns) : columns;
                view->m_history.push_back({{cells, cells + width}, continued});
                view->trimHistory();
            }
            return 1;
        },
        [](int columns, VTermScreenCell *cells, void *user) {
            auto *view = static_cast<OutputView *>(user);
            if (view->m_popAllowed <= 0 || view->m_history.empty())
                return 0;
            --view->m_popAllowed;
            const auto &line = view->m_history.back().cells;
            VTermScreenCell blank {};
            blank.width = 1;
            blank.fg.type = VTERM_COLOR_DEFAULT_FG;
            blank.bg.type = VTERM_COLOR_DEFAULT_BG;
            std::fill_n(cells, columns, blank);
            std::copy_n(line.begin(), qMin(columns, int(line.size())), cells);
            view->m_history.pop_back();
            return 1;
        },
        [](void *user) {
            auto *view = static_cast<OutputView *>(user);
            view->m_history.clear();
            view->m_scrollRow = 0;
            view->m_anchor = view->m_selectionEnd = {};
            view->m_selecting = false;
            view->m_searchMatch = {};
            return 1;
        },
    };

    vterm_set_utf8(m_terminal, 1);
    vterm_output_set_callback(m_terminal, [](const char *bytes, size_t length, void *user) {
        emit static_cast<OutputView *>(user)->input(QByteArray(bytes, qsizetype(length)));
    }, this);
    vterm_screen_set_callbacks(m_screen, &callbacks, this);
    vterm_screen_enable_altscreen(m_screen, 1);
    vterm_screen_enable_reflow(m_screen, true);
    vterm_screen_set_damage_merge(m_screen, VTERM_DAMAGE_SCREEN);
    setColors(true, QColor("#e3c27e"));
    vterm_screen_reset(m_screen, 1);
    setFontSize(13);

    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int row) {
        m_scrollRow = row;
        viewport()->update();
    });
}

OutputView::~OutputView()
{
    vterm_free(m_terminal);
}

void OutputView::setColors(bool dark, const QColor &accent)
{
    static const char *darkColors[] = {
        "#4a4c60", "#f2a2ae", "#8bcba4", "#f6d08b", "#a9d4ff", "#c5b5ff", "#a8e6c4", "#d4d5e0",
        "#6b6d84", "#ffc0ca", "#a6e0bd", "#ffe0a8", "#c4e0ff", "#cfc4ff", "#b6ecdb", "#f4f4fa",
    };
    static const char *lightColors[] = {
        "#1a1530", "#a12d48", "#287447", "#8a6420", "#2f5d99", "#65519e", "#1f7466", "#625e78",
        "#4d4c63", "#c0405c", "#2f8a55", "#a07a2a", "#3d72b5", "#7a64b8", "#2a8c7c", "#8a899c",
    };
    m_foreground = QColor(dark ? "#ecebe8" : "#1c1c1b");
    m_background = QColor(dark ? "#1b1b1c" : "#f1f0ec");
    m_accent = dark ? accent : accent.darker(185);
    const auto rgb = [](const QColor &color) {
        VTermColor value;
        vterm_color_rgb(&value, color.red(), color.green(), color.blue());
        return value;
    };
    const auto fg = rgb(m_foreground);
    const auto bg = rgb(m_background);
    vterm_state_set_default_colors(m_state, &fg, &bg);
    for (int i = 0; i < 16; ++i) {
        const auto entry = rgb(QColor((dark ? darkColors : lightColors)[i]));
        vterm_state_set_palette_color(m_state, i, &entry);
    }
    viewport()->update();
}

void OutputView::feed(const QByteArray &bytes)
{
    const bool follow = m_scrollRow == historySize();
    m_tail += bytes;
    m_tail = m_tail.sliced(qMax<qsizetype>(0, qMax(m_tail.lastIndexOf('\x1b'), m_tail.size() - 4096)));
    // Effacer l'écran ne dit pas à libvterm que la première ligne n'est plus la suite
    // de l'historique.
    static const QByteArray clearScreen = QByteArrayLiteral("\x1b[2J");
    for (qsizetype start = 0; start < bytes.size();) {
        const qsizetype clear = bytes.indexOf(clearScreen, start);
        const qsizetype end = clear < 0 ? bytes.size() : clear + clearScreen.size();
        vterm_input_write(m_terminal, bytes.constData() + start, size_t(end - start));
        if (clear >= 0)
            lineInfo(m_state, 0)->continuation = 0;
        if (!m_alternate && !m_history.empty() && !lineInfo(m_state, 0)->continuation)
            m_history.back().continued = false;
        start = end;
    }
    vterm_screen_flush_damage(m_screen);
    if (follow || m_alternateChanged)
        m_scrollRow = historySize();
    syncScrollBar();
    viewport()->update();
    if (m_alternateChanged) {
        m_alternateChanged = false;
        emit alternateScreenChanged();
    }
}

void OutputView::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    resizeGrid();
}

void OutputView::setFontSize(int pixels)
{
    m_fontSize = pixels;
    updateMetrics();
}

void OutputView::setFontFamily(const QString &family)
{
    if (m_fontFamily == family)
        return;
    m_fontFamily = family;
    updateMetrics();
}

void OutputView::setLineSpacing(int pixels)
{
    pixels = qBound(0, pixels, 12);
    if (m_lineSpacing == pixels)
        return;
    m_lineSpacing = pixels;
    updateMetrics();
}

void OutputView::updateMetrics()
{
    QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (!m_fontFamily.isEmpty())
        fixed.setFamily(m_fontFamily);
    fixed.setPixelSize(m_fontSize);
    setFont(fixed);
    const QFontMetrics metrics(fixed);
    m_cellWidth = qMax(1, metrics.horizontalAdvance(QLatin1Char('M')));
    m_cellHeight = metrics.height() + m_lineSpacing;
    m_baseline = metrics.ascent() + 1 + m_lineSpacing / 2;
    resizeGrid();
    viewport()->update();
}

void OutputView::setCursorStyle(int style)
{
    m_cursorStyle = qBound(0, style, 3);
    viewport()->update();
}

void OutputView::setCursorBlink(bool blink)
{
    m_cursorBlink = blink;
    m_blinkOn = true;
    if (blink && !m_blinkTimer) {
        m_blinkTimer = new QTimer(this);
        m_blinkTimer->setInterval(530);
        connect(m_blinkTimer, &QTimer::timeout, this, [this] {
            m_blinkOn = !m_blinkOn;
            viewport()->update();
        });
    }
    if (m_blinkTimer) {
        if (blink && hasFocus())
            m_blinkTimer->start();
        else
            m_blinkTimer->stop();
    }
    viewport()->update();
}

int OutputView::effectiveCursorShape() const
{
    switch (m_cursorStyle) {
    case 1: return VTERM_PROP_CURSORSHAPE_BLOCK;
    case 2: return VTERM_PROP_CURSORSHAPE_UNDERLINE;
    case 3: return VTERM_PROP_CURSORSHAPE_BAR_LEFT;
    default: return m_cursorShape;
    }
}

void OutputView::resizeGrid()
{
    // On réserve la largeur du défilement même quand la barre est masquée,
    // pour éviter de redimensionner le PTY quand l’historique apparaît.
    const int width = maximumViewportSize().width() - verticalScrollBar()->sizeHint().width();
    const int columns = qBound(2, (width - 2 * Padding) / m_cellWidth, 65535);
    const int rows = qBound(2, (viewport()->height() - 2 * Padding) / m_cellHeight, 65535);
    if (columns == m_columns && rows == m_rows)
        return;
    const bool follow = m_scrollRow == historySize();
    m_anchor = m_selectionEnd = {};
    m_selecting = false;
    m_searchMatch = {};
    m_resizing = true;
    if (m_alternate)
        resizeBehindAlternate(rows, columns);
    else
        resizePrimary(rows, columns);
    m_resizing = false;
    m_columns = columns;
    m_rows = rows;
    trimHistory();
    vterm_screen_flush_damage(m_screen);
    if (follow)
        m_scrollRow = historySize();
    syncScrollBar();
    emit sizeChanged(columns, rows);
}

// libvterm 0.3.3 recolle les lignes coupées, mais seulement à l'écran : il ignore
// l'historique, lit hors de l'écran si la première ligne est une suite, et perd du
// texte quand une ligne coupée dépasse en haut. On l'appelle donc par étapes où rien
// ne dépasse, en tenant nous-mêmes le compte des suites.
void OutputView::resizePrimary(int rows, int columns)
{
    // Assez pour toute ligne raisonnable, sans charger l'historique entier à l'écran.
    constexpr int MaxHead = 1000;
    // La place attendue du curseur : sous une ligne qui remplit toute la largeur,
    // libvterm le remonte à tort.
    VTermPos cursor {};
    vterm_state_get_cursorpos(m_state, &cursor);
    const auto setSize = [this, &cursor](int newRows, int newColumns) {
        vterm_set_size(m_terminal, newRows, newColumns);
        VTermPos actual {};
        vterm_state_get_cursorpos(m_state, &actual);
        if ((actual.row == cursor.row && actual.col == cursor.col) || endsMidSequence(m_tail))
            return;
        QByteArray move;
        if (actual.row != cursor.row)
            move = "\x1b[" + QByteArray::number(qAbs(cursor.row - actual.row)) + (cursor.row > actual.row ? 'B' : 'A');
        move += "\x1b[" + QByteArray::number(cursor.col + 1) + 'G';
        vterm_input_write(m_terminal, move.constData(), size_t(move.size()));
    };
    const auto separateRows = [this](int count) {
        for (int row = 0; row < count; ++row)
            lineInfo(m_state, row)->continuation = 0;
    };
    const auto textWidth = [this](int row, int width) {
        VTermScreenCell cell;
        while (width > 0 && !(vterm_screen_get_cell(m_screen, {row, width - 1}, &cell) && cell.chars[0]))
            --width;
        return width;
    };
    // Lignes occupées : jusqu'au dernier texte ou au curseur.
    const auto usedRows = [&cursor, &textWidth](int count, int width) {
        while (count > cursor.row + 1 && textWidth(count - 1, width) == 0)
            --count;
        return count;
    };

    const int blankRows = m_rows - usedRows(m_rows, m_columns);
    int height = m_rows;
    std::vector<bool> flags(size_t(height), false);
    for (int row = 0; row < height; ++row)
        flags[row] = lineInfo(m_state, row)->continuation;
    if (m_history.empty() || !m_history.back().continued)
        flags[0] = false;

    if (columns != m_columns) {
        // 1. Ramener à l'écran le début de la ligne coupée en haut.
        int head = 0;
        if (flags[0]) {
            while (head < MaxHead && head < int(m_history.size()) && m_history[m_history.size() - 1 - head].continued)
                ++head;
            separateRows(height);
            height += head;
            cursor.row += head;
            m_popAllowed = head;
            setSize(height, m_columns);
            flags.insert(flags.begin(), size_t(head), true);
            flags[0] = false;
            if (!m_history.empty())
                m_history.back().continued = false;
        }
        // 2. Changer la largeur, avec la place pour que rien ne sorte.
        int needed = 0;
        VTermPos moved = cursor;
        for (int row = 0; row < height;) {
            const int first = row++;
            while (row < height && flags[row])
                ++row;
            const int length = (row - 1 - first) * m_columns + textWidth(row - 1, m_columns);
            const int count = qMax(1, (length + columns - 1) / columns);
            if (cursor.row >= first && cursor.row < row) {
                const int offset = (cursor.row - first) * m_columns + cursor.col;
                moved.row = needed + qMin(offset / columns, count - 1);
                moved.col = offset / columns < count ? offset % columns : columns - 1;
            }
            needed += count;
        }
        for (int row = 0; row < height; ++row)
            lineInfo(m_state, row)->continuation = flags[row];
        height = std::max({needed, rows, m_rows});
        cursor = moved;
        m_popAllowed = 0;
        setSize(height, columns);
        flags.assign(size_t(height), false);
        for (int row = 1; row < height; ++row)
            flags[row] = lineInfo(m_state, row)->continuation;
        reflowHistory(columns);
    }

    // 3. Combler avec l'historique, en gardant le même vide sous le curseur.
    separateRows(height);
    const int filled = std::clamp(rows - blankRows - usedRows(height, columns), 0, int(m_history.size()));
    if (filled > 0) {
        const size_t first = m_history.size() - size_t(filled);
        std::vector<bool> popped;
        for (size_t line = first; line < m_history.size(); ++line)
            popped.push_back(line > 0 && m_history[line - 1].continued);
        flags.insert(flags.begin(), popped.begin(), popped.end());
        height += filled;
        cursor.row += filled;
        m_popAllowed = filled;
        setSize(height, columns);
        m_popAllowed = 0;
    }

    // 4. La hauteur voulue : le vide du bas part, puis le haut va dans l'historique.
    // Une colonne de plus pendant ce temps : aucune ligne n'est alors pleine, et
    // libvterm garde le curseur à sa place.
    m_continuations = std::move(flags);
    m_pushed = 0;
    m_pushColumns = columns;
    if (rows < height) {
        setSize(height, columns + 1);
        separateRows(height);
        cursor.row -= qMax(0, usedRows(height, columns) - rows);
        cursor.row = qMax(0, cursor.row);
        setSize(rows, columns + 1);
        separateRows(rows);
    }
    setSize(rows, columns);
    for (int row = 0; row < rows; ++row) {
        const size_t source = m_pushed + size_t(row);
        lineInfo(m_state, row)->continuation = source < m_continuations.size() && m_continuations[source];
    }
    m_continuations.clear();
}

// Un programme plein écran est affiché : libvterm ne donne plus accès aux lignes
// du shell, seulement gardées en vie jusqu'au premier changement de taille.
void OutputView::resizeBehindAlternate(int rows, int columns)
{
    m_continuations.clear();
    if (m_primaryLines) {
        for (int row = 0; row < m_rows; ++row)
            m_continuations.push_back(m_primaryLines[row].continuation);
        m_primaryLines[0].continuation = 0;
        m_primaryLines = nullptr;
    }
    if (!m_history.empty())
        m_history.back().continued = false;
    // Le programme redessine tout. Sans lignes à recoller, libvterm ne peut ni lire
    // hors de l'écran, ni perdre le curseur (il arrête alors tout le terminal).
    for (int row = 0; row < m_rows; ++row)
        lineInfo(m_state, row)->continuation = 0;
    m_pushed = 0;
    m_popAllowed = 0;
    m_pushColumns = m_columns;
    vterm_set_size(m_terminal, rows, columns);
    m_continuations.clear();
    if (!m_history.empty())
        m_history.back().continued = false;
    if (columns != m_columns)
        reflowHistory(columns);
}

void OutputView::reflowHistory(int columns)
{
    const auto contentWidth = [](const std::vector<VTermScreenCell> &cells) {
        size_t width = cells.size();
        while (width > 0 && !cells[width - 1].chars[0])
            --width;
        return width;
    };
    const size_t width = size_t(columns);
    int scrollRow = m_scrollRow;
    std::deque<HistoryLine> lines;
    for (size_t row = 0; row < m_history.size();) {
        const size_t first = row;
        while (row + 1 < m_history.size() && m_history[row].continued)
            ++row;
        const size_t last = row++;
        const size_t target = lines.size();
        const bool continued = m_history[last].continued;
        if (first == last && contentWidth(m_history[last].cells) <= width) {
            lines.push_back(std::move(m_history[last]));
            if (lines.back().cells.size() > width)
                lines.back().cells.resize(width);
        } else {
            std::vector<VTermScreenCell> cells;
            for (size_t part = first; part <= last; ++part) {
                const auto &source = m_history[part].cells;
                const size_t count = part < last ? source.size() : contentWidth(source);
                cells.insert(cells.end(), source.begin(), source.begin() + count);
            }
            // Un caractère large coupé au bord retrouve sa largeur.
            for (size_t cell = 0; cell + 1 < cells.size(); ++cell) {
                if (cells[cell + 1].chars[0] == WideContinuation)
                    cells[cell].width = 2;
            }
            size_t start = 0;
            do {
                const size_t end = std::min(start + width, cells.size());
                // Vide : start et end valent 0
                // cppcheck-suppress containerOutOfBounds
                lines.push_back({{cells.begin() + start, cells.begin() + end}, end < cells.size() || continued});
                start = end;
            } while (start < cells.size());
        }
        // Garder sous les yeux la ligne qu'on relisait.
        if (m_scrollRow >= int(first) && m_scrollRow <= int(last)) {
            const size_t offset = (size_t(m_scrollRow) - first) * size_t(m_columns) / width;
            scrollRow = int(std::min(target + offset, lines.size() - 1));
        }
    }
    if (m_scrollRow >= int(m_history.size()))
        scrollRow = int(lines.size());
    m_scrollRow = scrollRow;
    m_history = std::move(lines);
}

int OutputView::historySize() const
{
    return m_alternate ? 0 : int(m_history.size());
}

void OutputView::syncScrollBar()
{
    const int row = qBound(0, m_scrollRow, historySize());
    verticalScrollBar()->setRange(0, historySize());
    verticalScrollBar()->setPageStep(m_rows);
    verticalScrollBar()->setValue(row);
    m_scrollRow = row;
}

void OutputView::scrollToBottom()
{
    m_anchor = m_selectionEnd = {};
    m_selecting = false;
    verticalScrollBar()->setValue(historySize());
    viewport()->update();
}

void OutputView::setHistoryLimit(int lines)
{
    m_historyLimit = qMax(0, lines);
    trimHistory();
    syncScrollBar();
    viewport()->update();
}

void OutputView::trimHistory()
{
    const int dropped = int(m_history.size()) - m_historyLimit;
    if (dropped <= 0)
        return;
    m_history.erase(m_history.begin(), m_history.begin() + dropped);
    m_scrollRow = qMax(0, m_scrollRow - dropped);
    m_anchor.ry() = qMax(0, m_anchor.y() - dropped);
    m_selectionEnd.ry() = qMax(0, m_selectionEnd.y() - dropped);
    if (m_searchMatch.y() >= dropped)
        m_searchMatch.translate(0, -dropped);
    else
        m_searchMatch = {};
}

void OutputView::clearHistory()
{
    m_history.clear();
    m_searchMatch = {};
    scrollToBottom();
    syncScrollBar();
}

QColor OutputView::color(VTermColor value) const
{
    if (VTERM_COLOR_IS_DEFAULT_FG(&value))
        return m_foreground;
    if (VTERM_COLOR_IS_DEFAULT_BG(&value))
        return m_background;
    vterm_screen_convert_color_to_rgb(m_screen, &value);
    return QColor(value.rgb.red, value.rgb.green, value.rgb.blue);
}

VTermScreenCell OutputView::cellAt(int row, int column) const
{
    const int history = historySize();
    if (row < history && column < int(m_history[row].cells.size()))
        return m_history[row].cells[column];
    VTermScreenCell cell {};
    cell.width = 1;
    cell.fg.type = VTERM_COLOR_DEFAULT_FG;
    cell.bg.type = VTERM_COLOR_DEFAULT_BG;
    if (row >= history)
        vterm_screen_get_cell(m_screen, {row - history, column}, &cell);
    return cell;
}

void OutputView::paintEvent(QPaintEvent *event)
{
    QPainter painter(viewport());
    // Pas de fond : le ciel de la fenêtre se voit derrière le texte
    VTermPos cursor {};
    vterm_state_get_cursorpos(m_state, &cursor);
    const bool showCursor = m_cursorVisible && m_scrollRow == historySize() && (m_blinkOn || !hasFocus());
    const int cursorShape = effectiveCursorShape();

    for (int row = 0; row < m_rows; ++row) {
        const int y = Padding + row * m_cellHeight;
        if (y > event->rect().bottom() || y + m_cellHeight <= event->rect().top())
            continue;

        for (int col = 0; col < m_columns; ++col) {
            const auto cell = cellAt(m_scrollRow + row, col);
            if (cell.chars[0] == WideContinuation)
                continue;
            const int span = qBound(1, int(cell.width), m_columns - col);
            const QRect rect(Padding + col * m_cellWidth, y, span * m_cellWidth, m_cellHeight);
            QColor fg = color(cell.fg);
            QColor bg = color(cell.bg);
            if (cell.attrs.reverse)
                std::swap(fg, bg);
            const bool atCursor = showCursor && cursor.row == row && cursor.col == col;
            if (m_searchMatch.contains(col, m_scrollRow + row)
                || selected(m_scrollRow + row, col) || (span == 2 && selected(m_scrollRow + row, col + 1))
                || (atCursor && hasFocus() && cursorShape == VTERM_PROP_CURSORSHAPE_BLOCK)) {
                fg = m_background;
                bg = m_accent;
            }
            if (bg != m_background)
                painter.fillRect(rect, bg);
            if (cell.chars[0] && !cell.attrs.conceal) {
                QFont glyph = font();
                glyph.setBold(cell.attrs.bold);
                glyph.setItalic(cell.attrs.italic);
                glyph.setUnderline(cell.attrs.underline);
                glyph.setStrikeOut(cell.attrs.strike);
                painter.setFont(glyph);
                painter.setPen(fg);
                painter.save();
                painter.setClipRect(rect);
                painter.drawText(rect.left(), y + m_baseline, cellText(cell));
                painter.restore();
            } else if (cell.attrs.underline) {
                painter.fillRect(rect.left(), y + m_baseline + 1, rect.width(), 1, fg);
            }

            if (atCursor) {
                if (!hasFocus()) {
                    painter.setPen(m_accent);
                    painter.drawRect(rect.adjusted(0, 0, -1, -1));
                } else if (cursorShape == VTERM_PROP_CURSORSHAPE_UNDERLINE) {
                    painter.fillRect(rect.left(), rect.bottom() - 1, rect.width(), 2, m_accent);
                } else if (cursorShape == VTERM_PROP_CURSORSHAPE_BAR_LEFT) {
                    painter.fillRect(rect.left(), rect.top(), 2, rect.height(), m_accent);
                }
            }
        }
    }
}

bool OutputView::event(QEvent *event)
{
    // QWidget fait normalement de Tab un déplacement de focus.
    if (event->type() == QEvent::KeyPress) {
        keyPressEvent(static_cast<QKeyEvent *>(event));
        return true;
    }
    return QAbstractScrollArea::event(event);
}

void OutputView::keyPressEvent(QKeyEvent *event)
{
    sendKey(event);
}

void OutputView::sendKey(QKeyEvent *event)
{
    m_blinkOn = true;
    const int key = event->key();
    const auto keys = event->modifiers();
    if (keys == (Qt::ControlModifier | Qt::ShiftModifier)) {
        if (key == Qt::Key_C) {
            copySelection();
            return;
        }
        if (key == Qt::Key_V) {
            paste();
            return;
        }
    }
    if (!m_alternate && keys == Qt::ShiftModifier && (key == Qt::Key_PageUp || key == Qt::Key_PageDown)) {
        verticalScrollBar()->setValue(m_scrollRow + (key == Qt::Key_PageUp ? -m_rows : m_rows));
        return;
    }

    const bool altGr = keys.testFlag(Qt::GroupSwitchModifier)
        || (keys.testFlag(Qt::AltModifier) && keys.testFlag(Qt::ControlModifier)
            && !event->text().isEmpty() && event->text().at(0).isPrint());
    const bool alt = keys.testFlag(Qt::AltModifier) && !altGr;
    const VTermKey mapped = terminalKey(event);
    if (!altGr && mapped != VTERM_KEY_NONE) {
        scrollToBottom();
        auto mods = modifiers(keys);
        if (key == Qt::Key_Backtab)
            mods = static_cast<VTermModifier>(mods | VTERM_MOD_SHIFT);
        vterm_keyboard_key(m_terminal, mapped, mods);
        return;
    }
    if (!altGr && keys.testFlag(Qt::ControlModifier)) {
        const int character = controlCharacter(event);
        if (character >= 0) {
            scrollToBottom();
            QByteArray bytes(1, char(character));
            if (alt)
                bytes.prepend('\x1b');
            emit input(bytes);
        }
        return;
    }
    if (!event->text().isEmpty() && !keys.testFlag(Qt::MetaModifier)) {
        scrollToBottom();
        QByteArray bytes = event->text().toUtf8();
        if (alt)
            bytes.prepend('\x1b');
        emit input(bytes);
    }
}

void OutputView::sendText(const QString &text)
{
    if (!text.isEmpty()) {
        scrollToBottom();
        emit input(text.toUtf8());
    }
}

void OutputView::sendEnter()
{
    scrollToBottom();
    vterm_keyboard_key(m_terminal, VTERM_KEY_ENTER, VTERM_MOD_NONE);
}

void OutputView::inputMethodEvent(QInputMethodEvent *event)
{
    sendText(event->commitString());
    event->accept();
}

void OutputView::focusInEvent(QFocusEvent *event)
{
    QAbstractScrollArea::focusInEvent(event);
    vterm_state_focus_in(m_state);
    m_blinkOn = true;
    if (m_cursorBlink && m_blinkTimer)
        m_blinkTimer->start();
    viewport()->update();
}

void OutputView::focusOutEvent(QFocusEvent *event)
{
    QAbstractScrollArea::focusOutEvent(event);
    vterm_state_focus_out(m_state);
    if (m_blinkTimer)
        m_blinkTimer->stop();
    m_blinkOn = true;
    viewport()->update();
}

void OutputView::paste()
{
    QString text = QApplication::clipboard()->text();
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\r"));
    text.replace(QLatin1Char('\n'), QLatin1Char('\r'));
    text.removeIf([](QChar character) {
        return character.category() == QChar::Other_Control
            && character != QLatin1Char('\r') && character != QLatin1Char('\t');
    });
    if (text.isEmpty())
        return;
    scrollToBottom();
    vterm_keyboard_start_paste(m_terminal);
    emit input(text.toUtf8());
    vterm_keyboard_end_paste(m_terminal);
}

QPoint OutputView::cellPosition(const QPointF &point) const
{
    return {qBound(0, (int(point.x()) - Padding) / m_cellWidth, m_columns - 1),
        qBound(0, (int(point.y()) - Padding) / m_cellHeight, m_rows - 1)};
}

bool OutputView::selected(int row, int column) const
{
    if (m_anchor == m_selectionEnd)
        return false;
    const auto range = std::minmax(m_anchor, m_selectionEnd, before);
    const QPoint point(column, row);
    return !before(point, range.first) && !before(range.second, point);
}

void OutputView::copySelection() const
{
    if (m_anchor == m_selectionEnd)
        return;
    const auto range = std::minmax(m_anchor, m_selectionEnd, before);
    QString text;
    for (int row = range.first.y(); row <= range.second.y() && row < historySize() + m_rows; ++row) {
        const int start = row == range.first.y() ? range.first.x() : 0;
        const int end = row == range.second.y() ? range.second.x() : m_columns - 1;
        QString line;
        for (int column = start; column <= end && column < m_columns; ++column) {
            auto cell = cellAt(row, column);
            if (column == start && cell.chars[0] == WideContinuation && column > 0)
                cell = cellAt(row, column - 1);
            line += cellText(cell);
        }
        while (line.endsWith(QLatin1Char(' ')))
            line.chop(1);
        if (row != range.first.y())
            text += QLatin1Char('\n');
        text += line;
    }
    QApplication::clipboard()->setText(text);
}

void OutputView::selectAll()
{
    // S'arrête à la dernière ligne écrite, sans les lignes vides de l'écran.
    QList<int> columns;
    int last = historySize() + m_rows - 1;
    while (last >= 0 && rowText(last, columns).trimmed().isEmpty())
        --last;
    m_anchor = {};
    m_selectionEnd = last < 0 ? QPoint() : QPoint(m_columns - 1, last);
    viewport()->update();
}

QString OutputView::rowText(int row, QList<int> &columns) const
{
    QString text;
    columns.clear();
    for (int col = 0; col < m_columns; ++col) {
        const auto cell = cellAt(row, col);
        if (cell.chars[0] == WideContinuation)
            continue;
        if (!cell.chars[0] || cell.attrs.conceal) {
            text += QLatin1Char(' ');
            columns.append(col);
        } else if (cell.chars[0] <= 0xffff && !cell.chars[1]) {
            text += QChar(ushort(cell.chars[0]));
            columns.append(col);
        } else {
            const QString glyph = cellText(cell);
            text += glyph;
            for (qsizetype i = 0; i < glyph.size(); ++i)
                columns.append(col);
        }
    }
    return text;
}

void OutputView::clearSearch()
{
    m_searchMatch = {};
    viewport()->update();
}

bool OutputView::findText(const QString &text, bool backwards, bool restart)
{
    const QRect previous = restart ? QRect() : m_searchMatch;
    clearSearch();
    if (text.isEmpty())
        return false;

    const int rows = historySize() + m_rows;
    const int origin = previous.isValid() ? previous.y() : qMin(rows - 1, m_scrollRow + (backwards ? m_rows - 1 : 0));
    QList<int> columns;
    for (int step = 0; step <= rows; ++step) {
        const int row = (rows + origin + (backwards ? -step : step)) % rows;
        const QString line = rowText(row, columns);
        qsizetype start = backwards ? line.size() - 1 : 0;
        if (step == 0 && previous.isValid()) {
            const auto first = std::lower_bound(columns.cbegin(), columns.cend(), previous.x());
            start = std::distance(columns.cbegin(), first) + (backwards ? -1 : 1);
        }
        if (start < 0 || start >= line.size())
            continue;
        const qsizetype index = backwards ? line.lastIndexOf(text, start, Qt::CaseInsensitive)
                                          : line.indexOf(text, start, Qt::CaseInsensitive);
        if (index < 0)
            continue;
        const int first = columns[index];
        const int last = columns[index + text.size() - 1];
        m_searchMatch = QRect(first, row, last - first + 1, 1);
        verticalScrollBar()->setValue(qMin(row, historySize()));
        viewport()->update();
        return true;
    }
    return false;
}

QUrl OutputView::linkAt(const QPoint &cell) const
{
    static const QRegularExpression urls(QStringLiteral(R"re(\bhttps?://[^\s<>"'\x00-\x1f]+)re"),
        QRegularExpression::CaseInsensitiveOption);
    // Les lignes visuelles d'une même ligne logique peuvent contenir une seule URL.
    const int history = historySize();
    const auto continues = [this, history](int row) {
        return row > history && row < history + m_rows
            && vterm_state_get_lineinfo(m_state, row - history)->continuation;
    };
    int firstRow = cell.y();
    while (continues(firstRow))
        --firstRow;
    int lastRow = cell.y();
    while (lastRow >= history && continues(lastRow + 1))
        ++lastRow;

    QList<int> columns;
    QString text;
    qsizetype clicked = -1;
    for (int row = firstRow; row <= lastRow; ++row) {
        const QString line = rowText(row, columns);
        if (row == cell.y()) {
            const auto column = std::upper_bound(columns.cbegin(), columns.cend(), cell.x());
            if (column != columns.cbegin()) {
                const int startCol = *std::prev(column);
                const auto start = std::lower_bound(columns.cbegin(), column, startCol);
                clicked = text.size() + std::distance(columns.cbegin(), start);
            }
        }
        text += line;
    }
    if (clicked < 0)
        return {};

    auto matches = urls.globalMatch(text);
    while (matches.hasNext()) {
        const auto match = matches.next();
        if (clicked < match.capturedStart() || clicked >= match.capturedEnd())
            continue;
        QString address = match.captured();
        while (!address.isEmpty() && (QStringLiteral(".,;:!?").contains(address.back())
            || (address.endsWith(QLatin1Char(')')) && address.count(QLatin1Char(')')) > address.count(QLatin1Char('(')))))
            address.chop(1);
        if (clicked >= match.capturedStart() + address.size())
            continue;
        const QUrl url(address, QUrl::StrictMode);
        if (url.isValid() && !url.host().isEmpty())
            return url;
    }
    return {};
}

bool OutputView::reportMouse(const QInputEvent *event) const
{
    return m_mouseMode != VTERM_PROP_MOUSE_NONE && m_scrollRow == historySize()
        && !event->modifiers().testFlag(Qt::ShiftModifier);
}

void OutputView::mousePressEvent(QMouseEvent *event)
{
    setFocus();
    const auto pos = cellPosition(event->position());
    if (!reportMouse(event) && event->button() == Qt::LeftButton
        && event->modifiers().testFlag(Qt::ControlModifier)) {
        const QUrl url = linkAt(pos + QPoint(0, m_scrollRow));
        if (url.isValid()) {
            emit linkActivated(url);
            return;
        }
    }
    if (reportMouse(event)) {
        switch (event->button()) {
        case Qt::LeftButton: m_mouseButton = 1; break;
        case Qt::MiddleButton: m_mouseButton = 2; break;
        case Qt::RightButton: m_mouseButton = 3; break;
        default: return;
        }
        const auto mods = modifiers(event->modifiers());
        vterm_mouse_move(m_terminal, pos.y(), pos.x(), mods);
        vterm_mouse_button(m_terminal, m_mouseButton, true, mods);
    } else if (event->button() == Qt::MiddleButton) {
        if (m_middlePaste)
            paste();
    } else if (event->button() == Qt::RightButton) {
        // Si un programme capte la souris, Maj+clic droit ouvre le menu.
        emit contextMenuRequested(event->globalPosition().toPoint());
    } else if (event->button() == Qt::LeftButton) {
        m_anchor = m_selectionEnd = pos + QPoint(0, m_scrollRow);
        m_selecting = true;
        viewport()->update();
    }
}

void OutputView::mouseMoveEvent(QMouseEvent *event)
{
    const auto pos = cellPosition(event->position());
    if (m_selecting) {
        m_selectionEnd = pos + QPoint(0, m_scrollRow);
        viewport()->update();
    } else if (reportMouse(event)) {
        viewport()->setCursor(Qt::ArrowCursor);
        vterm_mouse_move(m_terminal, pos.y(), pos.x(), modifiers(event->modifiers()));
    } else {
        const bool link = event->modifiers().testFlag(Qt::ControlModifier)
            && linkAt(pos + QPoint(0, m_scrollRow)).isValid();
        viewport()->setCursor(link ? Qt::PointingHandCursor : Qt::IBeamCursor);
    }
}

void OutputView::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_mouseButton) {
        const auto pos = cellPosition(event->position());
        const auto mods = modifiers(event->modifiers());
        vterm_mouse_move(m_terminal, pos.y(), pos.x(), mods);
        vterm_mouse_button(m_terminal, m_mouseButton, false, mods);
        m_mouseButton = 0;
    }
    if (event->button() == Qt::LeftButton) {
        if (m_selecting && m_copyOnSelect && hasSelection())
            copySelection();
        m_selecting = false;
    }
}

void OutputView::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() == Qt::ControlModifier) {
        const int step = event->angleDelta().y() > 0 ? 1 : event->angleDelta().y() < 0 ? -1 : 0;
        if (step)
            emit zoomRequested(step);
        event->accept();
        return;
    }
    m_wheelDelta += event->angleDelta().y();
    const int steps = m_wheelDelta / 120;
    m_wheelDelta %= 120;
    if (reportMouse(event) || (m_alternate && !event->modifiers().testFlag(Qt::ShiftModifier))) {
        const auto pos = cellPosition(event->position());
        const auto mods = modifiers(event->modifiers());
        for (int step = 0; step < qAbs(steps); ++step) {
            if (reportMouse(event)) {
                vterm_mouse_move(m_terminal, pos.y(), pos.x(), mods);
                vterm_mouse_button(m_terminal, steps > 0 ? 4 : 5, true, mods);
            } else {
                vterm_keyboard_key(m_terminal, steps > 0 ? VTERM_KEY_UP : VTERM_KEY_DOWN, mods);
            }
        }
    } else if (steps) {
        verticalScrollBar()->setValue(m_scrollRow - 3 * steps);
    }
    event->accept();
}
