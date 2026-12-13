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
        { QStringLiteral("lilac"), QStringLiteral("#b7a8ff") },
        { QStringLiteral("mint"), QStringLiteral("#8fd3c1") },
        { QStringLiteral("rose"), QStringLiteral("#f0a3a3") },
        { QStringLiteral("sky"), QStringLiteral("#9cc3f5") },
        { QStringLiteral("sun"), QStringLiteral("#e6b980") },
    }.value(palette, QStringLiteral("#b7a8ff"));
}

QString styleSheet(bool dark, const QString &accent)
{
    const QString panel = dark ? QStringLiteral("#131314") : QStringLiteral("#fbfbf9");
    const QString text = dark ? QStringLiteral("#ecebe8") : QStringLiteral("#1c1c1b");
    const QString muted = dark ? QStringLiteral("#8d8b86") : QStringLiteral("#7a7873");
    const QString hover = dark ? QStringLiteral("#232324") : QStringLiteral("#e8e6e1");
    const QString border = dark ? QStringLiteral("#2a2a2b") : QStringLiteral("#dddbd6");
    // Qt dessine des coins carrés dès que le rayon dépasse la moitié de la
    // hauteur : les min-height gardent les arrondis quelle que soit la police.
    QString style = QStringLiteral(R"(
        QWidget#surface { background: @night; border: 1px solid %6; border-radius: @window; }
        QWidget#surface[windowMaximized="true"] { border: 0; border-radius: 0; }
        QLabel { color: %2; }
        QLabel#title { font-size: 13px; }
        QTabBar::tab { background: transparent; color: %3; border: 0; border-bottom: 1px solid transparent;
                       padding: 4px 0; margin-right: 22px; font-size: 13px; }
        QTabBar::tab:selected { color: %2; border-bottom: 1px solid %4; }
        QTabBar::tab:hover:!selected { color: %2; }
        QLineEdit#terminalSearch { background: transparent; color: %2; border: 0; border-bottom: 1px solid %6;
                                   border-radius: 0; padding: 4px 0; min-height: 20px; font-size: 13px;
                                   selection-background-color: @veil30; selection-color: %2; }
        QLineEdit#terminalSearch:focus { border-bottom-color: @veil30; }
        QLabel#message, QLabel#status { color: %3; font-size: 12px; }
        QLabel#footer { color: %3; font-size: 11px; }
        QLabel#statusDot { background: #8bcba4; border-radius: 3px; }
        QLabel#statusDot[busy="true"] { background: %4; }
        QFrame#outputPanel { background: transparent; border: 0; }
        QLineEdit#ask { background: transparent; color: %2; border: 0; border-bottom: 1px solid %6; border-radius: 0;
                        padding: 4px 0; margin: 0 120px; min-height: 24px; font-size: 13px;
                        selection-background-color: @veil30; selection-color: %2; }
        QLineEdit#ask:focus { border-bottom-color: @veil30; }
        QLabel#proposal { color: %2; font-size: 13px; }
        QPushButton#run { background: transparent; color: %4; border: 0; padding: 4px 2px; font-size: 13px; }
        QPushButton#run:hover, QPushButton#run:focus { color: %2; }
        QPushButton#word, QToolButton#word { background: transparent; color: %3; border: 0; padding: 4px 2px;
                                             font-size: 13px; }
        QPushButton#word:hover, QPushButton#word:focus, QToolButton#word:hover { color: %2; }
        QPushButton#clear { background: %1; color: %2; border: 1px solid transparent; border-radius: @item;
                            padding: 5px 11px; font-size: 12px; min-height: 18px; }
        QPushButton#clear:hover { background: %5; }
        QPushButton#clear:focus { border-color: %4; }
        QPushButton#clear:disabled { color: %3; }
        QToolButton { background: transparent; color: %3; border: 0; font-size: 15px; padding: 2px 4px; }
        QToolButton:hover, QToolButton:pressed, QToolButton:focus { color: %2; }
        QToolButton[titleButton="true"] { background: transparent; color: %3; border: 0; padding: 0;
                                           font-size: 13px; }
        QToolButton[titleButton="true"]:hover, QToolButton[titleButton="true"]:focus,
        QToolButton[titleButton="true"]:checked { color: %2; }
        QTabBar QToolButton#closeTab { background: transparent; color: %3; border: 0;
                               margin: 0 0 0 8px; font-size: 13px; }
        QToolButton#closeTab:hover, QToolButton#closeTab:pressed { color: %2; }
        QFrame#terminalMenuPanel { background: %1; border: 1px solid %6; border-radius: @menu; }
        QScrollArea#menuScroll, QWidget#menuContent { background: %1; border: 0; }
        QLabel#menuHeading { color: @faint; font-size: 11px; }
        QPushButton#menuItem { background: transparent; color: %3; border: 0; border-radius: 0;
                               padding: 0; text-align: left; font-size: 13px; }
        QPushButton#menuItem:hover, QPushButton#menuItem:focus { color: %2; padding-left: 4px; }
        QPushButton#menuItem:disabled { color: @faint; }
        QLabel#zoomLabel { color: %3; font-size: 13px; }
        QPushButton#zoomButton { background: transparent; color: %3; border: 0; border-radius: 0;
                                 padding: 0; text-align: center; font-size: 13px; }
        QPushButton#zoomButton:hover { color: %2; }
        QPushButton#zoomButton:disabled { color: @faint; }
        QFrame#outputPanel QScrollBar:vertical { background: transparent; width: 6px; margin: 4px 0; }
        QFrame#outputPanel QScrollBar::handle:vertical { background: %3; border-radius: 3px; min-height: 20px; }
        QFrame#outputPanel QScrollBar::add-line:vertical,
        QFrame#outputPanel QScrollBar::sub-line:vertical { height: 0; }
        QFrame#outputPanel QScrollBar::add-page:vertical,
        QFrame#outputPanel QScrollBar::sub-page:vertical { background: transparent; }
        QFrame#dialogSurface { background: %1; border: 1px solid %6; border-radius: @menu; }
        QLabel#dialogTitle { font-size: 20px; font-weight: 300; }
        QLabel#dialogError { color: #e8928d; font-size: 12px; }
        QDialog QLabel { font-size: 13px; }
        QDialog QLabel#dialogTitle { font-size: 20px; }
        QFrame#section { background: transparent; border: 0; }
        QLabel#sectionTitle { color: %3; font-size: 12px; }
        QFrame#card { background: transparent; border: 0; }
        QDialog QLineEdit, QDialog QSpinBox, QDialog QComboBox {
            background: transparent; color: %2; border: 0; border-bottom: 1px solid %6; border-radius: 0;
            padding: 4px 2px; font-size: 13px; min-height: 18px;
            selection-background-color: @veil30; selection-color: %2; }
        QDialog QLineEdit:focus, QDialog QSpinBox:focus, QDialog QComboBox:focus { border-bottom-color: @veil30; }
        QDialog QComboBox::drop-down { border: 0; width: 16px; }
        QDialog QComboBox::down-arrow { image: none; width: 0; }
        QDialog QComboBox QAbstractItemView { background: %1; color: %2; border: 1px solid %6;
            selection-background-color: @veil10; selection-color: %2; outline: 0; padding: 4px; }
        QDialog QToolButton { background: transparent; color: %3; border: 0; font-size: 15px; }
        QDialog QToolButton:hover, QDialog QToolButton:pressed { color: %2; }
        QDialog QPushButton { background: transparent; color: %3; border: 0; padding: 4px 6px;
            font-size: 13px; min-height: 16px; }
        QDialog QPushButton:hover, QDialog QPushButton:focus { color: %2; }
        QDialog QPushButton#primary { color: %4; }
        QDialog QPushButton#primary:hover, QDialog QPushButton#primary:focus { color: %2; }
        QDialog QPushButton#destructive { color: #e8928d; }
        QDialog QPushButton#destructive:hover, QDialog QPushButton#destructive:focus { color: %2; }
        QMessageBox QLabel { font-size: 13px; padding: 6px; }
        QToolTip { background: %5; color: %2; border: 1px solid %6; border-radius: @item;
                   padding: 0 5px; font-size: 12px; }
)").arg(panel, text, muted, accent, hover, border);
    const std::pair<const char *, int> shapes[] = {
        {"@window", WindowMetrics::RadiusWindow}, {"@menu", WindowMetrics::RadiusMenu},
        {"@card", WindowMetrics::RadiusCard}, {"@control", WindowMetrics::RadiusControl},
        {"@item", WindowMetrics::RadiusMenuItem},
    };
    for (const auto &[name, radius] : shapes)
        style.replace(QLatin1String(name), QStringLiteral("%1px").arg(radius));
    style.replace(QLatin1String("@faint"), dark ? QStringLiteral("#64625e") : QStringLiteral("#a19f99"));
    style.replace(QLatin1String("@night"), dark ? QStringLiteral("#131314") : QStringLiteral("#fbfbf9"));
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

// Le fond du terminal : du papier uni (Calme)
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

        // Calme : du papier, sans étoiles ni lueur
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
    surface->setProperty("skyText", QColor(dark ? QStringLiteral("#ecebe8") : QStringLiteral("#1c1c1b")));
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
