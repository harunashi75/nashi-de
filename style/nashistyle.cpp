#include "nashistyle.h"

#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFileInfo>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QToolButton>

namespace
{
// Mesures de NashiKit (kit/windowmetrics.h), à l'échelle des applications
// tierces, plus denses que celles de Nashi
// Calme (design/calme/apps.html) : coins à peine adoucis, traits fins
constexpr int ControlHeight = 34;
constexpr qreal ControlRadius = 6;
constexpr qreal MenuRadius = 8;
constexpr qreal MenuItemRadius = 4;
constexpr qreal FrameRadius = 8;
constexpr qreal TipRadius = 6;
constexpr qreal IndicatorRadius = 3;
constexpr int MenuPadding = 8;
constexpr int ScrollBarExtent = 10;
constexpr int SliderGroove = 2;
constexpr int SliderHandle = 12;

QColor mix(const QColor &base, const QColor &over, qreal amount)
{
    return QColor::fromRgbF(base.redF() + (over.redF() - base.redF()) * amount,
                            base.greenF() + (over.greenF() - base.greenF()) * amount,
                            base.blueF() + (over.blueF() - base.blueF()) * amount,
                            base.alphaF() + (over.alphaF() - base.alphaF()) * amount);
}

QColor alpha(QColor color, qreal value)
{
    color.setAlphaF(value);
    return color;
}

bool enabled(const QStyleOption *option)
{
    return option->state & QStyle::State_Enabled;
}

bool hovered(const QStyleOption *option)
{
    return enabled(option) && (option->state & QStyle::State_MouseOver);
}

bool focused(const QStyleOption *option)
{
    return enabled(option) && (option->state & QStyle::State_HasFocus)
        && (option->state & QStyle::State_KeyboardFocusChange);
}

// Couleurs des surfaces, d'après la palette
QColor buttonColor(const QPalette &palette, bool hover, bool pressed)
{
    const QColor base = palette.color(QPalette::Button);
    const QColor text = palette.color(QPalette::ButtonText);
    if (pressed)
        return mix(base, text, 0.16);
    return hover ? mix(base, text, 0.08) : base;
}

QColor accentColor(const QPalette &palette, bool hover, bool pressed)
{
    const QColor accent = palette.color(QPalette::Highlight);
    if (pressed)
        return accent.darker(112);
    return hover ? accent.lighter(108) : accent;
}

QColor outlineColor(const QPalette &palette)
{
    return alpha(palette.color(QPalette::WindowText), 0.16);
}

QColor fieldOutlineColor(const QPalette &palette)
{
    return alpha(palette.color(QPalette::Text), 0.28);
}

void fillRounded(QPainter *painter, const QRectF &rect, qreal radius, const QColor &fill,
                 const QColor &border = Qt::transparent, qreal borderWidth = 1)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const qreal r = std::min(radius, std::min(rect.width(), rect.height()) / 2);
    if (border.alpha() > 0 && borderWidth > 0) {
        const qreal half = borderWidth / 2;
        painter->setPen(QPen(border, borderWidth));
        painter->setBrush(fill);
        painter->drawRoundedRect(rect.adjusted(half, half, -half, -half), std::max<qreal>(r - half, 0),
                                 std::max<qreal>(r - half, 0));
    } else {
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawRoundedRect(rect, r, r);
    }
    painter->restore();
}

// Chevron au trait, comme les glyphes de NashiKit
void drawChevron(QPainter *painter, const QRectF &rect, Qt::ArrowType direction, const QColor &color,
                 qreal maxSize = 10)
{
    const qreal size = std::min({rect.width(), rect.height(), maxSize});
    const QPointF c = rect.center();
    const qreal a = size / 2;
    const qreal b = size / 4;
    QPolygonF points;
    switch (direction) {
    case Qt::UpArrow:
        points << QPointF(c.x() - a, c.y() + b) << QPointF(c.x(), c.y() - b) << QPointF(c.x() + a, c.y() + b);
        break;
    case Qt::DownArrow:
        points << QPointF(c.x() - a, c.y() - b) << QPointF(c.x(), c.y() + b) << QPointF(c.x() + a, c.y() - b);
        break;
    case Qt::LeftArrow:
        points << QPointF(c.x() + b, c.y() - a) << QPointF(c.x() - b, c.y()) << QPointF(c.x() + b, c.y() + a);
        break;
    default:
        points << QPointF(c.x() - b, c.y() - a) << QPointF(c.x() + b, c.y()) << QPointF(c.x() - b, c.y() + a);
        break;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPolyline(points);
    painter->restore();
}

void drawField(QPainter *painter, const QRectF &rect, const QStyleOption *option, qreal radius = ControlRadius)
{
    const QPalette &palette = option->palette;
    const bool focus = enabled(option) && (option->state & QStyle::State_HasFocus);
    const QColor fill = palette.color(QPalette::Base);
    if (focus)
        fillRounded(painter, rect, radius, fill, alpha(palette.color(QPalette::WindowText), 0.55), 1.5);
    else
        fillRounded(painter, rect, radius, fill,
                    hovered(option) ? alpha(palette.color(QPalette::Text), 0.42) : fieldOutlineColor(palette));
}

// Le trait d'une barre de progression, centré dans la place du widget
QRectF thinBar(const QRectF &rect, bool horizontal)
{
    return horizontal ? QRectF(rect.left(), rect.center().y() - 1.5, rect.width(), 3)
                      : QRectF(rect.center().x() - 1.5, rect.top(), 3, rect.height());
}

void drawFocusRing(QPainter *painter, const QRectF &rect, const QPalette &palette, qreal radius)
{
    fillRounded(painter, rect, radius, Qt::transparent, alpha(palette.color(QPalette::WindowText), 0.55), 1.5);
}

bool isMenuOrTip(const QWidget *widget)
{
    return qobject_cast<const QMenu *>(widget) || (widget && widget->inherits("QTipLabel"));
}
}

NashiStyle::NashiStyle()
    : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion")))
{
    setObjectName(QStringLiteral("Nashi"));
}

QString NashiStyle::name() const
{
    return QStringLiteral("Nashi");
}

int NashiStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    switch (metric) {
    case PM_ButtonMargin:
        return 14;
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical:
        return 0;
    case PM_DefaultFrameWidth:
        return 2;
    case PM_ComboBoxFrameWidth:
    case PM_SpinBoxFrameWidth:
        return 4;
    case PM_ScrollBarExtent:
        return ScrollBarExtent;
    case PM_ScrollBarSliderMin:
        return 36;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return 18;
    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing:
        return 8;
    case PM_MenuHMargin:
    case PM_MenuVMargin:
        return MenuPadding;
    case PM_MenuPanelWidth:
        return 1;
    case PM_SubMenuOverlap:
        return -MenuPadding - 1;
    case PM_MenuBarItemSpacing:
        return 2;
    case PM_MenuBarPanelWidth:
        return 0;
    case PM_MenuBarHMargin:
    case PM_MenuBarVMargin:
        return 3;
    case PM_SliderThickness:
    case PM_SliderControlThickness:
        return SliderHandle + 4;
    case PM_SliderLength:
        return SliderHandle;
    case PM_TabBarTabHSpace:
        return 28;
    case PM_TabBarTabVSpace:
        return 14;
    case PM_TabBarBaseOverlap:
        return 0;
    case PM_TabBarTabShiftHorizontal:
    case PM_TabBarTabShiftVertical:
        return 0;
    case PM_ToolTipLabelFrameWidth:
        return 8;
    case PM_ProgressBarChunkWidth:
        return 1;
    case PM_SplitterWidth:
        return 3;
    case PM_ToolBarFrameWidth:
    case PM_ToolBarItemMargin:
        return 0;
    case PM_ToolBarItemSpacing:
        return 4;
    case PM_ToolBarHandleExtent:
        return 8;
    default:
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

int NashiStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
                          QStyleHintReturn *returnData) const
{
    switch (hint) {
    case SH_ComboBox_Popup:
        return true;
    case SH_ComboBox_ListMouseTracking:
    case SH_Menu_MouseTracking:
    case SH_MenuBar_MouseTracking:
        return true;
    case SH_ScrollView_FrameOnlyAroundContents:
        return true;
    case SH_ScrollBar_ContextMenu:
        return true;
    case SH_ItemView_ShowDecorationSelected:
        return true;
    case SH_DialogButtonBox_ButtonsHaveIcons:
        return false;
    case SH_Widget_Animation_Duration:
        return 160;
    case SH_Menu_Scrollable:
        return true;
    case SH_TabBar_Alignment:
        return Qt::AlignLeft;
    case SH_ToolTip_Mask:
    case SH_Menu_Mask:
        // Coins arrondis par la transparence, pas par un masque
        return false;
    default:
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
}

QSize NashiStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
                                   const QWidget *widget) const
{
    QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
    switch (type) {
    case CT_PushButton:
        if (const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            if (!button->text.isEmpty())
                result.setWidth(std::max(result.width(), 80));
        }
        result.setHeight(std::max(result.height(), ControlHeight));
        break;
    case CT_LineEdit:
    case CT_ComboBox:
    case CT_SpinBox:
        result.setHeight(std::max(result.height(), ControlHeight));
        if (type == CT_ComboBox)
            result.rwidth() += 8;
        break;
    case CT_MenuItem:
        if (const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (item->menuItemType == QStyleOptionMenuItem::Separator)
                result.setHeight(item->text.isEmpty() ? 9 : std::max(result.height(), 28));
            else
                result.setHeight(std::max(result.height(), 30));
            result.rwidth() += 12;
        }
        break;
    case CT_MenuBarItem:
        result = QSize(size.width() + 20, std::max(size.height() + 10, 28));
        break;
    case CT_ProgressBar:
        // Kirigami demande la taille sans contenu : une barre fine au moins
        if (option && (option->state & State_Horizontal))
            result.setHeight(std::max(result.height(), 8));
        else
            result.setWidth(std::max(result.width(), 8));
        break;
    case CT_TabBarTab:
        result.setHeight(std::max(result.height(), 32));
        break;
    case CT_ToolButton:
        result = result.expandedTo(QSize(30, 30));
        break;
    default:
        break;
    }
    return result;
}

QRect NashiStyle::subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget) const
{
    QRect rect = QProxyStyle::subElementRect(element, option, widget);
    switch (element) {
    case SE_LineEditContents:
        if (const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option); frame && frame->lineWidth > 0)
            rect.adjust(6, 0, -6, 0);
        break;
    case SE_ProgressBarGroove:
    case SE_ProgressBarContents:
        if (const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            // Barre fine ; le pourcentage garde sa place à droite
            const bool horizontal = bar->state & State_Horizontal;
            const QRect label = proxy()->subElementRect(SE_ProgressBarLabel, option, widget);
            QRect bounds = option->rect;
            if (bar->textVisible && horizontal)
                bounds.setRight(label.left() - 6);
            const int thickness = 8;
            rect = horizontal ? QRect(bounds.left(), bounds.center().y() - thickness / 2 + 1, bounds.width(), thickness)
                              : QRect(bounds.center().x() - thickness / 2 + 1, bounds.top(), thickness, bounds.height());
        }
        break;
    case SE_ProgressBarLabel:
        if (const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            if (bar->state & State_Horizontal) {
                const int width = option->fontMetrics.horizontalAdvance(QStringLiteral("100 %")) + 4;
                rect = QRect(option->rect.right() - width + 1, option->rect.top(), width, option->rect.height());
            }
        }
        break;
    default:
        break;
    }
    return rect;
}

QRect NashiStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl,
                                 const QWidget *widget) const
{
    if (control == CC_ScrollBar) {
        // Ni flèches ni piste : la poignée seule sur toute la longueur
        if (const auto *bar = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            const QRect area = bar->rect;
            const bool horizontal = bar->orientation == Qt::Horizontal;
            const int length = horizontal ? area.width() : area.height();
            const int range = bar->maximum - bar->minimum;
            int handle = length;
            if (range > 0) {
                handle = int(qint64(bar->pageStep) * length / (range + bar->pageStep));
                handle = std::clamp(handle, std::min(proxy()->pixelMetric(PM_ScrollBarSliderMin, bar, widget), length),
                                    length);
            }
            const int start = sliderPositionFromValue(bar->minimum, bar->maximum, bar->sliderPosition,
                                                      length - handle, bar->upsideDown);
            const auto span = [&](int from, int size) {
                return horizontal ? QRect(area.left() + from, area.top(), size, area.height())
                                  : QRect(area.left(), area.top() + from, area.width(), size);
            };
            switch (subControl) {
            case SC_ScrollBarSlider:
                return span(start, handle);
            case SC_ScrollBarSubPage:
                return span(0, start);
            case SC_ScrollBarAddPage:
                return span(start + handle, length - start - handle);
            case SC_ScrollBarGroove:
                return area;
            default:
                return {};
            }
        }
    }
    if (control == CC_Slider) {
        if (const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            const bool horizontal = slider->orientation == Qt::Horizontal;
            const QRect area = slider->rect;
            const int length = (horizontal ? area.width() : area.height()) - SliderHandle;
            const int position = sliderPositionFromValue(slider->minimum, slider->maximum, slider->sliderPosition,
                                                         length, slider->upsideDown);
            switch (subControl) {
            case SC_SliderHandle:
                return horizontal ? QRect(area.left() + position, area.center().y() - SliderHandle / 2 + 1,
                                          SliderHandle, SliderHandle)
                                  : QRect(area.center().x() - SliderHandle / 2 + 1, area.top() + position,
                                          SliderHandle, SliderHandle);
            case SC_SliderGroove:
                return horizontal ? QRect(area.left(), area.center().y() - SliderGroove / 2 + 1, area.width(), SliderGroove)
                                  : QRect(area.center().x() - SliderGroove / 2 + 1, area.top(), SliderGroove, area.height());
            default:
                break;
            }
        }
    }
    QRect rect = QProxyStyle::subControlRect(control, option, subControl, widget);
    // Même retrait du texte que dans les champs de saisie
    if ((control == CC_ComboBox && subControl == SC_ComboBoxEditField)
        || (control == CC_SpinBox && subControl == SC_SpinBoxEditField))
        rect.adjust(6, 0, 0, 0);
    return rect;
}

void NashiStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                               const QWidget *widget) const
{
    const QPalette &palette = option->palette;
    const QRectF rect = option->rect;

    switch (element) {
    case PE_PanelButtonCommand: {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool pressed = option->state & (State_Sunken | State_On);
        const bool primary = button && (button->features & QStyleOptionButton::DefaultButton) && enabled(option);
        if (button && (button->features & QStyleOptionButton::Flat) && !pressed && !hovered(option)) {
            if (focused(option))
                drawFocusRing(painter, rect, palette, ControlRadius);
            return;
        }
        // Calme : pas d’aplat d’accent ; le bouton principal est cerclé de lumière
        // (la couleur des liens, qui est celle d’Airi dans les schémas Nashi)
        const QColor fill = buttonColor(palette, hovered(option), pressed);
        fillRounded(painter, rect, ControlRadius, fill,
                    primary ? palette.color(QPalette::Link) : outlineColor(palette));
        if (focused(option))
            drawFocusRing(painter, rect, palette, ControlRadius);
        return;
    }
    case PE_PanelButtonBevel:
        fillRounded(painter, rect, ControlRadius, buttonColor(palette, hovered(option), option->state & State_Sunken),
                    outlineColor(palette));
        return;
    case PE_PanelButtonTool: {
        const bool pressed = option->state & (State_Sunken | State_On);
        // Boutons de barre d'outils : plats, un fond au survol
        if (pressed)
            fillRounded(painter, rect, 9, alpha(palette.color(QPalette::Highlight), 0.30));
        else if (hovered(option) && (option->state & State_AutoRaise || !(option->state & State_Raised)))
            fillRounded(painter, rect, 9, alpha(palette.color(QPalette::WindowText), 0.10));
        else if (!(option->state & State_AutoRaise) && (option->state & State_Raised))
            fillRounded(painter, rect, 9, buttonColor(palette, hovered(option), false), outlineColor(palette));
        if (focused(option))
            drawFocusRing(painter, rect, palette, 9);
        return;
    }
    case PE_FrameDefaultButton:
        return;
    case PE_FrameFocusRect:
        // Le contrôle dessine lui-même son anneau ; les vues gardent le leur
        if (qobject_cast<const QAbstractItemView *>(widget))
            QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    case PE_PanelLineEdit:
        if (const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option)) {
            if (frame->lineWidth > 0) {
                drawField(painter, rect, option);
                return;
            }
            // Éditeur dans une vue : fond simple
            painter->fillRect(option->rect, palette.color(QPalette::Base));
            return;
        }
        break;
    case PE_FrameLineEdit:
        return;
    case PE_Frame:
    case PE_FrameWindow:
        fillRounded(painter, rect, 6, Qt::transparent, outlineColor(palette));
        return;
    case PE_FrameGroupBox:
        fillRounded(painter, rect, FrameRadius, alpha(palette.color(QPalette::WindowText), 0.03), outlineColor(palette));
        return;
    case PE_FrameTabWidget:
        fillRounded(painter, rect, FrameRadius, palette.color(QPalette::Window), outlineColor(palette));
        return;
    case PE_FrameTabBarBase:
        return;
    case PE_PanelMenu:
    case PE_FrameMenu:
        if (isMenuOrTip(widget) && widget->testAttribute(Qt::WA_TranslucentBackground)) {
            if (element == PE_PanelMenu)
                fillRounded(painter, rect, MenuRadius, palette.color(QPalette::Window), outlineColor(palette));
            return;
        }
        if (element == PE_PanelMenu)
            painter->fillRect(option->rect, palette.color(QPalette::Window));
        else
            fillRounded(painter, rect, 0, Qt::transparent, outlineColor(palette));
        return;
    case PE_PanelMenuBar:
        painter->fillRect(option->rect, palette.color(QPalette::Window));
        return;
    case PE_PanelTipLabel:
        if (widget && widget->testAttribute(Qt::WA_TranslucentBackground))
            fillRounded(painter, rect, TipRadius, palette.color(QPalette::ToolTipBase), outlineColor(palette));
        else
            painter->fillRect(option->rect, palette.color(QPalette::ToolTipBase));
        return;
    case PE_IndicatorCheckBox: {
        const QRectF box = rect.adjusted(1, 1, -1, -1);
        const bool on = option->state & (State_On | State_NoChange);
        if (on && enabled(option)) {
            fillRounded(painter, box, IndicatorRadius, accentColor(palette, hovered(option), option->state & State_Sunken));
        } else {
            fillRounded(painter, box, IndicatorRadius, palette.color(QPalette::Base),
                        hovered(option) ? palette.color(QPalette::Highlight) : alpha(palette.color(QPalette::Text), 0.45),
                        1.5);
            if (on)
                fillRounded(painter, box, IndicatorRadius, alpha(palette.color(QPalette::Text), 0.25));
        }
        if (on) {
            const QColor ink = enabled(option) ? palette.color(QPalette::HighlightedText) : palette.color(QPalette::Text);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(QPen(ink, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const qreal s = box.width();
            const QPointF o = box.topLeft();
            if (option->state & State_NoChange)
                painter->drawLine(QPointF(o.x() + s * 0.28, o.y() + s / 2), QPointF(o.x() + s * 0.72, o.y() + s / 2));
            else
                painter->drawPolyline(QPolygonF{QPointF(o.x() + s * 0.26, o.y() + s * 0.52),
                                                QPointF(o.x() + s * 0.43, o.y() + s * 0.68),
                                                QPointF(o.x() + s * 0.75, o.y() + s * 0.34)});
            painter->restore();
        }
        if (focused(option))
            drawFocusRing(painter, rect.adjusted(-2, -2, 2, 2), palette, IndicatorRadius + 2);
        return;
    }
    case PE_IndicatorRadioButton: {
        const QRectF circle = rect.adjusted(1, 1, -1, -1);
        const bool on = option->state & State_On;
        const qreal round = circle.width() / 2;
        if (on && enabled(option))
            fillRounded(painter, circle, round, accentColor(palette, hovered(option), option->state & State_Sunken));
        else
            fillRounded(painter, circle, round, palette.color(QPalette::Base),
                        hovered(option) ? palette.color(QPalette::Highlight) : alpha(palette.color(QPalette::Text), 0.45),
                        1.5);
        if (on) {
            const qreal dot = circle.width() * 0.4;
            const QColor ink = enabled(option) ? palette.color(QPalette::HighlightedText) : palette.color(QPalette::Text);
            fillRounded(painter, QRectF(circle.center().x() - dot / 2, circle.center().y() - dot / 2, dot, dot), dot / 2, ink);
        }
        if (focused(option))
            drawFocusRing(painter, rect.adjusted(-2, -2, 2, 2), palette, rect.width());
        return;
    }
    case PE_IndicatorArrowUp:
    case PE_IndicatorArrowDown:
    case PE_IndicatorArrowLeft:
    case PE_IndicatorArrowRight: {
        const Qt::ArrowType direction = element == PE_IndicatorArrowUp ? Qt::UpArrow
            : element == PE_IndicatorArrowDown                         ? Qt::DownArrow
            : element == PE_IndicatorArrowLeft                         ? Qt::LeftArrow
                                                                       : Qt::RightArrow;
        QColor color = palette.color(QPalette::ButtonText);
        if (!enabled(option))
            color = alpha(color, 0.45);
        drawChevron(painter, rect, direction, color);
        return;
    }
    case PE_IndicatorButtonDropDown:
    case PE_IndicatorToolBarHandle:
        return;
    case PE_IndicatorToolBarSeparator: {
        const QRectF r = rect;
        painter->save();
        painter->setPen(QPen(outlineColor(palette), 1));
        if (option->state & State_Horizontal)
            painter->drawLine(QPointF(r.center().x(), r.top() + 4), QPointF(r.center().x(), r.bottom() - 4));
        else
            painter->drawLine(QPointF(r.left() + 4, r.center().y()), QPointF(r.right() - 4, r.center().y()));
        painter->restore();
        return;
    }
    case PE_PanelItemViewItem:
        if (const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            // Sélection et survol arrondis dans les listes à une colonne
            const auto *view = qobject_cast<const QAbstractItemView *>(widget);
            const bool single = item->viewItemPosition == QStyleOptionViewItem::OnlyOne
                || item->viewItemPosition == QStyleOptionViewItem::Invalid;
            const bool selected = item->state & State_Selected;
            if (single && view && (selected || hovered(option))) {
                const QColor fill = selected
                    ? (item->state & State_Active ? palette.color(QPalette::Highlight)
                                                  : alpha(palette.color(QPalette::Highlight), 0.55))
                    : alpha(palette.color(QPalette::Highlight), palette.color(QPalette::Window).lightness() > 128 ? 0.38 : 0.20);
                fillRounded(painter, rect.adjusted(1, 1, -1, -1), 8, fill);
                return;
            }
            if (!selected && hovered(option)) {
                painter->fillRect(option->rect, alpha(palette.color(QPalette::Highlight), 0.20));
                return;
            }
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void NashiStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                             const QWidget *widget) const
{
    const QPalette &palette = option->palette;
    switch (element) {
    case CE_PushButtonLabel:
        // Calme : le bouton principal garde l'encre, seul son trait change
        break;
    case CE_MenuItem:
        if (const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            // Calme : pas de trait entre les groupes, un peu d'air suffit
            if (item->menuItemType == QStyleOptionMenuItem::Separator && item->text.isEmpty())
                return;
            QStyleOptionMenuItem copy(*item);
            // Des mots pâles ; celui qu'on vise passe à l'encre sur un voile léger
            const bool selected = (item->state & State_Selected) && enabled(option);
            if (selected) {
                fillRounded(painter, option->rect, MenuItemRadius, alpha(palette.color(QPalette::WindowText), 0.06));
                copy.state &= ~State_Selected;
            } else if (enabled(option)) {
                const QColor soft = palette.color(QPalette::PlaceholderText);
                for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
                    copy.palette.setColor(role, soft);
            }
            // Le fond reste celui du menu arrondi
            copy.palette.setBrush(QPalette::Window, Qt::transparent);
            copy.palette.setBrush(QPalette::Button, Qt::transparent);
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;
    case CE_MenuBarItem:
        if (const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            painter->fillRect(option->rect, palette.color(QPalette::Window));
            const bool active = (item->state & State_Selected) && enabled(option);
            if (active)
                fillRounded(painter, QRectF(option->rect).adjusted(1, 2, -1, -2), 8,
                            item->state & State_Sunken ? alpha(palette.color(QPalette::Highlight), 0.30)
                                                       : alpha(palette.color(QPalette::WindowText), 0.10));
            const int flags = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
            proxy()->drawItemText(painter, item->rect, flags, palette, enabled(option), item->text, QPalette::WindowText);
            return;
        }
        break;
    case CE_MenuBarEmptyArea:
        painter->fillRect(option->rect, palette.color(QPalette::Window));
        return;
    case CE_MenuEmptyArea:
    case CE_MenuTearoff:
        return;
    case CE_ProgressBarGroove: {
        // Calme : un trait fin, pas une jauge
        const bool horizontal = option->state & State_Horizontal;
        fillRounded(painter, thinBar(option->rect, horizontal), 1.5,
                    mix(palette.color(QPalette::Button), palette.color(QPalette::ButtonText), 0.12));
        return;
    }
    case CE_ProgressBarContents:
        if (const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            const bool horizontal = bar->state & State_Horizontal;
            const QRectF groove = thinBar(option->rect, horizontal);
            // Calme : ce qui est fait, à l'encre
            const QColor accent = enabled(option) ? palette.color(QPalette::WindowText)
                                                  : alpha(palette.color(QPalette::WindowText), 0.35);
            if (bar->minimum == 0 && bar->maximum == 0) {
                // Occupé : un segment qui va et vient
                const qreal size = (horizontal ? groove.width() : groove.height()) * 0.3;
                const qreal travel = (horizontal ? groove.width() : groove.height()) - size;
                const int period = 2000;
                const qreal phase = (bar->progress % period) / qreal(period);
                const qreal at = travel * (phase < 0.5 ? phase * 2 : 2 - phase * 2);
                const QRectF part = horizontal ? QRectF(groove.left() + at, groove.top(), size, groove.height())
                                               : QRectF(groove.left(), groove.top() + at, groove.width(), size);
                fillRounded(painter, part, 1.5, accent);
                return;
            }
            const qreal range = qreal(bar->maximum) - bar->minimum;
            const qreal fraction = range > 0 ? std::clamp((qreal(bar->progress) - bar->minimum) / range, 0.0, 1.0) : 0;
            if (fraction <= 0)
                return;
            const bool inverted = bar->invertedAppearance != (bar->direction == Qt::RightToLeft && horizontal);
            QRectF part = groove;
            if (horizontal) {
                part.setWidth(std::max(groove.width() * fraction, groove.height()));
                if (inverted)
                    part.moveRight(groove.right());
            } else {
                part.setHeight(std::max(groove.height() * fraction, groove.width()));
                if (!bar->bottomToTop != inverted)
                    part.moveBottom(groove.bottom());
            }
            fillRounded(painter, part, 1.5, accent);
            return;
        }
        break;
    case CE_ProgressBarLabel:
        if (const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            if (bar->state & State_Horizontal)
                proxy()->drawItemText(painter, option->rect, Qt::AlignRight | Qt::AlignVCenter, palette,
                                      enabled(option), bar->text, QPalette::WindowText);
            return;
        }
        break;
    case CE_TabBarTabShape:
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
            // Onglets en pilules, comme NSegmented
            const QRectF r = QRectF(option->rect).adjusted(2, 3, -2, -3);
            if (tab->state & State_Selected)
                fillRounded(painter, r, ControlRadius, buttonColor(palette, false, false), outlineColor(palette));
            else if (hovered(option))
                fillRounded(painter, r, ControlRadius, alpha(palette.color(QPalette::WindowText), 0.08));
            if (focused(option))
                drawFocusRing(painter, r, palette, ControlRadius);
            return;
        }
        break;
    case CE_HeaderSection: {
        painter->fillRect(option->rect, palette.color(QPalette::Base));
        const QRectF r = option->rect;
        painter->save();
        painter->setPen(QPen(outlineColor(palette), 1));
        painter->drawLine(QPointF(r.left(), r.bottom() + 0.5), QPointF(r.right(), r.bottom() + 0.5));
        if (const auto *header = qstyleoption_cast<const QStyleOptionHeader *>(option);
            header && header->position != QStyleOptionHeader::End && header->position != QStyleOptionHeader::OnlyOneSection)
            painter->drawLine(QPointF(r.right() + 0.5, r.top() + 6), QPointF(r.right() + 0.5, r.bottom() - 6));
        painter->restore();
        return;
    }
    case CE_HeaderEmptyArea:
        painter->fillRect(option->rect, palette.color(QPalette::Base));
        return;
    case CE_ToolBar:
        painter->fillRect(option->rect, palette.color(QPalette::Window));
        return;
    case CE_Splitter:
        if (hovered(option))
            painter->fillRect(option->rect, alpha(palette.color(QPalette::Highlight), 0.5));
        return;
    case CE_ShapedFrame:
        if (const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option)) {
            if (frame->frameShape == QFrame::HLine || frame->frameShape == QFrame::VLine) {
                const QRectF r = option->rect;
                painter->save();
                painter->setPen(QPen(outlineColor(palette), 1));
                if (frame->frameShape == QFrame::HLine)
                    painter->drawLine(QPointF(r.left(), r.center().y() + 0.5), QPointF(r.right(), r.center().y() + 0.5));
                else
                    painter->drawLine(QPointF(r.center().x() + 0.5, r.top()), QPointF(r.center().x() + 0.5, r.bottom()));
                painter->restore();
                return;
            }
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void NashiStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                                    const QWidget *widget) const
{
    const QPalette &palette = option->palette;
    switch (control) {
    case CC_ScrollBar:
        if (const auto *bar = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            // Barre fine sans piste (NScrollBar), plus épaisse au survol
            const bool horizontal = bar->orientation == Qt::Horizontal;
            const bool active = hovered(option) || (bar->activeSubControls & SC_ScrollBarSlider);
            const bool pressed = (bar->state & State_Sunken) && (bar->activeSubControls & SC_ScrollBarSlider);
            if (bar->maximum == bar->minimum)
                return;
            const QRect handle = proxy()->subControlRect(control, bar, SC_ScrollBarSlider, widget);
            const qreal thickness = active || pressed ? 8 : 5;
            QRectF r = handle;
            if (horizontal)
                r = QRectF(r.left() + 2, r.bottom() - 2 - thickness + 1, r.width() - 4, thickness);
            else
                r = QRectF(r.right() - 2 - thickness + 1, r.top() + 2, thickness, r.height() - 4);
            const QColor ink = palette.color(QPalette::WindowText);
            fillRounded(painter, r, thickness / 2, alpha(ink, pressed ? 0.75 : active ? 0.55 : 0.35));
            return;
        }
        break;
    case CC_Slider:
        if (const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            const bool horizontal = slider->orientation == Qt::Horizontal;
            const QRectF groove = proxy()->subControlRect(control, slider, SC_SliderGroove, widget);
            const QRectF handle = proxy()->subControlRect(control, slider, SC_SliderHandle, widget);
            const QColor accent = enabled(option) ? palette.color(QPalette::WindowText)
                                                  : alpha(palette.color(QPalette::WindowText), 0.35);
            // Piste (NSlider) : un trait, la part faite à l'encre jusqu'au point
            fillRounded(painter, groove, SliderGroove / 2.0,
                        mix(palette.color(QPalette::Button), palette.color(QPalette::ButtonText), 0.14));
            QRectF filled = groove;
            if (horizontal) {
                if (slider->upsideDown)
                    filled.setLeft(handle.center().x());
                else
                    filled.setRight(handle.center().x());
            } else {
                if (slider->upsideDown)
                    filled.setBottom(handle.center().y());
                else
                    filled.setTop(handle.center().y());
            }
            fillRounded(painter, filled, SliderGroove / 2.0, accent);

            if (slider->tickPosition != QSlider::NoTicks && slider->tickInterval > 0) {
                painter->save();
                painter->setPen(QPen(alpha(palette.color(QPalette::WindowText), 0.35), 1));
                const int length = (horizontal ? slider->rect.width() : slider->rect.height()) - SliderHandle;
                for (int value = slider->minimum; value <= slider->maximum; value += slider->tickInterval) {
                    const qreal at = sliderPositionFromValue(slider->minimum, slider->maximum, value, length,
                                                             slider->upsideDown) + SliderHandle / 2.0;
                    if (horizontal)
                        painter->drawLine(QPointF(slider->rect.left() + at + 0.5, slider->rect.bottom() - 3),
                                          QPointF(slider->rect.left() + at + 0.5, slider->rect.bottom()));
                    else
                        painter->drawLine(QPointF(slider->rect.right() - 3, slider->rect.top() + at + 0.5),
                                          QPointF(slider->rect.right(), slider->rect.top() + at + 0.5));
                }
                painter->restore();
            }

            // Le point, à l'encre ; cerclé de lumière quand il a le clavier
            const bool focus = focused(option);
            const QRectF dot = handle.adjusted(2, 2, -2, -2);
            fillRounded(painter, dot, dot.width() / 2, accent,
                        focus ? palette.color(QPalette::Highlight) : Qt::transparent, focus ? 1.5 : 0);
            return;
        }
        break;
    case CC_ComboBox:
        if (const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
            const QRectF r = option->rect;
            if (combo->editable) {
                drawField(painter, r, option);
            } else {
                const bool pressed = option->state & State_On;
                fillRounded(painter, r, ControlRadius, buttonColor(palette, hovered(option), pressed), outlineColor(palette));
                if (focused(option))
                    drawFocusRing(painter, r, palette, ControlRadius);
            }
            const QRect arrow = proxy()->subControlRect(control, combo, SC_ComboBoxArrow, widget);
            QColor color = palette.color(combo->editable ? QPalette::Text : QPalette::ButtonText);
            if (!enabled(option))
                color = alpha(color, 0.45);
            drawChevron(painter, QRectF(arrow).adjusted(0, 0, -4, 0), Qt::DownArrow, color);
            return;
        }
        break;
    case CC_SpinBox:
        if (const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
            if (spin->frame)
                drawField(painter, option->rect, option);
            QColor color = palette.color(QPalette::Text);
            const auto arrow = [&](SubControl part, Qt::ArrowType direction, bool allowed) {
                const QRectF area = proxy()->subControlRect(control, spin, part, widget);
                if (area.isEmpty())
                    return;
                if ((spin->activeSubControls & part) && allowed && enabled(option))
                    fillRounded(painter, area.adjusted(1, direction == Qt::UpArrow ? 4 : 1, -5, direction == Qt::UpArrow ? -1 : -4), 6,
                                alpha(palette.color(QPalette::Text), spin->state & State_Sunken ? 0.18 : 0.10));
                drawChevron(painter, area.adjusted(0, direction == Qt::UpArrow ? 3 : 0, -4, direction == Qt::UpArrow ? 0 : -3),
                            direction, allowed && enabled(option) ? color : alpha(color, 0.35), 7);
            };
            if (spin->buttonSymbols != QAbstractSpinBox::NoButtons) {
                arrow(SC_SpinBoxUp, Qt::UpArrow, spin->stepEnabled & QAbstractSpinBox::StepUpEnabled);
                arrow(SC_SpinBoxDown, Qt::DownArrow, spin->stepEnabled & QAbstractSpinBox::StepDownEnabled);
            }
            return;
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QPalette NashiStyle::standardPalette() const
{
    // NashiLight, pour les programmes lancés hors de la session Nashi
    QPalette palette;
    const QColor window(251, 251, 249), base(251, 251, 249), button(241, 240, 236), text(28, 28, 27);
    const QColor muted(92, 90, 85), accent(240, 225, 194), ink(28, 28, 27);
    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, QColor(246, 245, 242));
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, Qt::white);
    palette.setColor(QPalette::Highlight, accent);
    palette.setColor(QPalette::HighlightedText, ink);
    palette.setColor(QPalette::ToolTipBase, base);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::PlaceholderText, muted);
    palette.setColor(QPalette::Link, QColor(138, 100, 32));
    palette.setColor(QPalette::LinkVisited, QColor(138, 100, 32));
    palette.setColor(QPalette::Light, Qt::white);
    palette.setColor(QPalette::Midlight, QColor(246, 243, 236));
    palette.setColor(QPalette::Mid, QColor(208, 205, 197));
    palette.setColor(QPalette::Dark, QColor(168, 165, 157));
    palette.setColor(QPalette::Shadow, QColor(66, 64, 58));
    palette.setColor(QPalette::Accent, accent);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        palette.setColor(QPalette::Disabled, role, muted);
    return palette;
}

// LibreOffice peint le tour de la page avec « Mid », un gris qui pèse plus que
// la page ; ses propres réglages n'ont qu'une couleur pour le jour et la nuit
void NashiStyle::polish(QPalette &palette)
{
    QProxyStyle::polish(palette);
    static const bool office = QFileInfo(QCoreApplication::applicationFilePath()).fileName() == QLatin1String("soffice.bin");
    if (!office)
        return;
    const QColor window = palette.color(QPalette::Active, QPalette::Window);
    palette.setColor(QPalette::Mid, mix(window, Qt::black, window.lightness() > 127 ? 0.05 : 0.3));
}

void NashiStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    if (qobject_cast<QAbstractButton *>(widget) || qobject_cast<QComboBox *>(widget)
        || qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QScrollBar *>(widget)
        || qobject_cast<QSlider *>(widget) || qobject_cast<QTabBar *>(widget) || qobject_cast<QMenuBar *>(widget)
        || qobject_cast<QHeaderView *>(widget) || qobject_cast<QLineEdit *>(widget)) {
        widget->setAttribute(Qt::WA_Hover);
    }
    if (auto *view = qobject_cast<QAbstractItemView *>(widget))
        view->viewport()->setAttribute(Qt::WA_Hover);
    // Menus et bulles arrondis : fond transparent autour des coins
    if (isMenuOrTip(widget) && !widget->testAttribute(Qt::WA_WState_Created)) {
        widget->setAttribute(Qt::WA_TranslucentBackground);
        widget->setProperty("_nashi_translucent", true);
    }
}

void NashiStyle::unpolish(QWidget *widget)
{
    if (widget->property("_nashi_translucent").toBool()) {
        widget->setAttribute(Qt::WA_TranslucentBackground, false);
        widget->setProperty("_nashi_translucent", QVariant());
    }
    QProxyStyle::unpolish(widget);
}
