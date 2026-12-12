#include "terminalstyle.h"

#include "windowmetrics.h"

#include <QDialog>
#include <QFrame>
#include <QHash>
#include <QIcon>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QWidget>

#include <cmath>

namespace TerminalStyle {

QString accent(const QString &palette)
{
    return QHash<QString, QString> {
        { QStringLiteral("lilac"), QStringLiteral("#c5b5ff") },
        { QStringLiteral("mint"), QStringLiteral("#a8e6c4") },
        { QStringLiteral("rose"), QStringLiteral("#ffb5c7") },
        { QStringLiteral("sky"), QStringLiteral("#a9d4ff") },
        { QStringLiteral("sun"), QStringLiteral("#f6d08b") },
    }.value(palette, QStringLiteral("#c5b5ff"));
}

QString styleSheet(bool dark, const QString &accent)
{
    const QString panel = dark ? QStringLiteral("#110f19") : QStringLiteral("#f8f7ff");
    const QString surface = dark ? QStringLiteral("#1e1b2c") : QStringLiteral("#ece8fb");
    const QString text = dark ? QStringLiteral("#f3f0ff") : QStringLiteral("#1a1530");
    const QString muted = dark ? QStringLiteral("#b7b2cc") : QStringLiteral("#625e78");
    const QString hover = dark ? QStringLiteral("#2a2638") : QStringLiteral("#e0daf6");
    const QString border = dark ? QStringLiteral("#434454") : QStringLiteral("#ded9ec");
    // Qt dessine des coins carrés dès que le rayon dépasse la moitié de la
    // hauteur : les min-height gardent les arrondis quelle que soit la police.
    QString style = QStringLiteral(R"(
        QWidget#surface { background: @night; border: 1px solid %7; border-radius: @window; }
        QWidget#surface[windowMaximized="true"] { border: 0; border-radius: 0; }
        QLabel { color: %3; }
        QLabel#title { font-size: 14px; font-weight: 700; }
        QTabBar::tab { background: %2; color: %4; border: 1px solid transparent;
                       border-radius: @control; padding: 8px 14px; margin-right: 6px; min-height: 18px; }
        QTabBar::tab:selected { background: %5; color: #1a1530; }
        QTabBar::tab:hover:!selected { background: %6; }
        QLineEdit#terminalSearch { background: %2; color: %3; border: 1px solid %7;
                                   border-radius: @control; padding: 6px 10px; min-height: 20px; }
        QLabel#message, QLabel#status { color: %4; font-size: 12px; }
        QLabel#footer { color: %4; font-size: 11px; }
        QLabel#statusDot { background: #8bcba4; border-radius: 3px; }
        QLabel#statusDot[busy="true"] { background: %5; }
        QFrame#outputPanel { background: @veil6; border: 1px solid @line; border-radius: @card; }
        QLineEdit#ask { background: %1; color: %3; border: 1px solid %7; border-radius: 19px;
                        padding: 0 16px; min-height: 36px; font-size: 13px;
                        selection-background-color: %5; selection-color: #1a1530; }
        QLineEdit#ask:focus { border: 2px solid %5; }
        QLabel#proposal { color: %3; font-size: 13px; }
        QPushButton#run { background: %5; color: #1a1530; border: 2px solid transparent; border-radius: @item;
                          padding: 4px 14px; font-size: 12px; font-weight: 600; min-height: 18px; }
        QPushButton#run:focus { border-color: %3; }
        QPushButton#clear { background: %1; color: %3; border: 1px solid transparent; border-radius: @item;
                            padding: 5px 11px; font-size: 12px; min-height: 18px; }
        QPushButton#clear:hover { background: %6; }
        QPushButton#clear:focus { border-color: %5; }
        QPushButton#clear:disabled { color: %4; }
        QToolButton { background: %2; color: %3; border: 1px solid transparent; border-radius: 14px; font-size: 16px; }
        QToolButton:hover, QToolButton:pressed { background: %6; }
        QToolButton:focus { border-color: %5; }
        QToolButton:checked { background: %5; color: #1a1530; }
        QToolButton[titleButton="true"] { background: @veil10; border-radius: 12px; padding: 0; }
        QToolButton[titleButton="true"]:hover { background: @veil15; }
        QToolButton[titleButton="true"]:pressed { background: @veil30; }
        QToolButton#terminalMenu { background: transparent; border-radius: @hamburger; }
        QToolButton#terminalMenu:hover { background: @veil10; }
        QToolButton#terminalMenu:checked, QToolButton#terminalMenu:pressed { background: @veil30; }
        QTabBar QToolButton#closeTab { background: transparent; color: %4; border: 0; border-radius: 6px;
                               margin: 0 7px; font-size: 14px; }
        QToolButton#closeTab:hover, QToolButton#closeTab:pressed { background: %6; }
        QTabBar QToolButton#closeTab[onSelected="true"] { color: #1a1530; }
        QTabBar QToolButton#closeTab[onSelected="true"]:hover,
        QTabBar QToolButton#closeTab[onSelected="true"]:pressed { background: rgba(26, 21, 48, 40); }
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
            selection-background-color: %5; selection-color: #1a1530; }
        QDialog QSpinBox { padding: 0 6px; }
        QDialog QLineEdit:focus, QDialog QSpinBox:focus { border-color: %5; }
        QDialog QToolButton { background: %1; border-radius: @item; }
        QDialog QToolButton:hover, QDialog QToolButton:pressed { background: %6; }
        QDialog QPushButton { background: %2; color: %3; border: 2px solid transparent; border-radius: @control;
            padding: 7px 16px; font-size: 13px; font-weight: 600; min-height: 16px; }
        QDialog QPushButton:hover { background: %6; }
        QDialog QPushButton:focus { border-color: %5; }
        QDialog QPushButton#primary { background: %5; color: #1a1530; }
        QDialog QPushButton#primary:focus { border-color: %3; }
        QDialog QPushButton#destructive { background: #ff7b8e; color: #1a1530; }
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
    style.replace(QLatin1String("@night"), dark ? QStringLiteral("#07060d") : QStringLiteral("#ece9f8"));
    const QColor tone(accent);
    const auto tinted = [&tone](int alpha) {
        return QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(tone.red()).arg(tone.green()).arg(tone.blue()).arg(alpha);
    };
    style.replace(QLatin1String("@veil6"), tinted(dark ? 15 : 30));
    style.replace(QLatin1String("@line"), tinted(dark ? 46 : 128));
    const QColor veil(text);
    for (const int percent : {10, 15, 30})
        style.replace(QStringLiteral("@veil%1").arg(percent), QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(veil.red()).arg(veil.green()).arg(veil.blue()).arg(percent * 255 / 100));
    style.replace(QLatin1String("@hamburger"), QStringLiteral("%1px").arg(WindowMetrics::TitleMenuButtonRadius));
    return style;
}

namespace {

// Le ciel d'Orbite (kit/NSky.qml), immobile : le terminal reste au calme
class SkySurface final : public QWidget
{
public:
    using QWidget::QWidget;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QStyleOption option;
        option.initFrom(this);
        QPainter painter(this);
        style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);

        const QColor accent = property("skyAccent").value<QColor>();
        const QColor text = property("skyText").value<QColor>();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);

        QRadialGradient glow(rect().center(), qMax(width(), height()) * 0.48);
        QColor core = accent;
        core.setAlphaF(0.11);
        glow.setColorAt(0, core);
        core.setAlphaF(0);
        glow.setColorAt(1, core);
        painter.setBrush(glow);
        painter.drawRect(rect());

        for (int i = 0; i < 90; ++i) {
            const double x = std::fmod(i * 0.61803398875, 1.0);
            const double y = std::fmod(i * 0.75487766625, 1.0);
            const double depth = std::fmod(i * 0.56984029099, 1.0);
            QColor star = i % 3 == 0 ? accent : text;
            star.setAlphaF(0.12 + 0.38 * std::abs(std::sin(depth + x * 9)));
            painter.setBrush(star);
            const double size = 1 + depth * 2;
            painter.drawEllipse(QRectF(12 + x * (width() - 24), 12 + y * (height() - 24), size, size));
        }
    }
};

}

QWidget *skySurface(QWidget *parent)
{
    return new SkySurface(parent);
}

void paintSky(QWidget *surface, bool dark, const QString &accent)
{
    surface->setProperty("skyAccent", QColor(accent));
    surface->setProperty("skyText", QColor(dark ? QStringLiteral("#f3f0ff") : QStringLiteral("#1a1530")));
    surface->update();
}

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

void frameless(QDialog &dialog)
{
    dialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setAttribute(Qt::WA_TranslucentBackground);
    auto *surface = new QFrame(&dialog);
    surface->setObjectName(QStringLiteral("dialogSurface"));
    surface->lower();
}

}
