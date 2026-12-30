#include "interface_style.h"

#include "interface_scale.h"
#include "theme.h"

#include <QPainter>
#include <QPen>
#include <QScopedValueRollback>
#include <QStyleOption>
#include <QStyleOptionComplex>

namespace {

/** Draws an outline over what Fusion drew. */
void drawLine(QPainter &painter, const QRect &rect, double radius, const QPen &pen) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(pen);
    const double in = pen.widthF() / 2;
    painter.drawRoundedRect(QRectF(rect).adjusted(in, in, -in, -in), scaled(radius), scaled(radius));
    painter.restore();
}

/** Draws the outline of a control in high contrast, in the colour of its text. */
void drawOutline(QPainter &painter, const QStyleOption &option, const QRect &rect, double radius = 2) {
    const bool isFocused = option.state & QStyle::State_HasFocus, isEnabled = option.state & QStyle::State_Enabled;
    drawLine(painter, rect, radius,
             QPen(option.palette.color(isFocused ? QPalette::Highlight : QPalette::WindowText), scaled(isFocused ? 2.0 : 1.0),
                  isEnabled ? Qt::SolidLine : Qt::DotLine));
}

/**
 * Draws the outline of a box to tick, or of a field to type or choose in: what is seen of it while it is empty, so it has 3:1 to
 * every ground of its theme (R-APP-026 C8). `isInSelectedRow` is for the box of a list or a menu; it is not read from the option,
 * because a combo box calls itself selected while it has the focus.
 */
void drawEntry(QPainter &painter, const QStyleOption &option, double radius, bool strongLines, bool isInSelectedRow = false) {
    const bool isEnabled = option.state & QStyle::State_Enabled, isFocused = option.state & QStyle::State_HasFocus;
    const auto &palette = option.palette;
    auto colour = palette.color(isEnabled && !strongLines ? QPalette::PlaceholderText : QPalette::WindowText);
    if (isFocused)
        colour = viewColours(palette).accent; // Highlight is too dark for a line on the dark window
    if (isEnabled && isInSelectedRow)
        colour = palette.color(QPalette::WindowText); // boxes of rows that touch stay apart, which the text colour of the row would join
    drawLine(painter, option.rect, radius,
             QPen(colour, scaled(isFocused ? 2.0 : 1.0), isEnabled || !strongLines ? Qt::SolidLine : Qt::DotLine));
}

} // namespace

InterfaceStyle::InterfaceStyle(bool strongLines) : QProxyStyle(QStringLiteral("fusion")), m_strongLines(strongLines) {}

int InterfaceStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    if (m_asking)
        return QProxyStyle::pixelMetric(metric, option, widget);
    const QScopedValueRollback asking(m_asking, true);
    const int length = QProxyStyle::pixelMetric(metric, option, widget);
    return length > 0 ? scaled(length) : length; // others say "ask elsewhere"
}

void InterfaceStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    QProxyStyle::drawPrimitive(element, option, painter, widget);
    switch (element) {
    case PE_IndicatorCheckBox:
        drawEntry(*painter, *option, 2, m_strongLines, option->state & State_Selected);
        break;
    case PE_FrameLineEdit:
        drawEntry(*painter, *option, 2, m_strongLines);
        break;
    case PE_IndicatorRadioButton:
        drawEntry(*painter, *option, option->rect.height() / 2.0 / interfaceScale(), m_strongLines);
        break;
    case PE_FrameMenu:
    case PE_FrameGroupBox:
    case PE_FrameTabWidget:
    case PE_PanelButtonCommand:
    case PE_PanelTipLabel:
        if (m_strongLines)
            drawOutline(*painter, *option, option->rect);
        break;
    case PE_Frame:
        if (m_strongLines)
            drawOutline(*painter, *option, option->rect, 0);
        break;
    default:
        break;
    }
}

void InterfaceStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    QProxyStyle::drawControl(element, option, painter, widget);
    if (m_strongLines && element == CE_TabBarTabShape)
        drawOutline(*painter, *option, option->rect);
}

void InterfaceStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                                        const QWidget *widget) const {
    QProxyStyle::drawComplexControl(control, option, painter, widget);
    if (control == CC_ComboBox || control == CC_SpinBox)
        drawEntry(*painter, *option, 2, m_strongLines);
    if (!m_strongLines)
        return;
    if (control == CC_ScrollBar) {
        auto slider = proxy()->subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
        painter->fillRect(slider.adjusted(scaled(3), scaled(3), -scaled(3), -scaled(3)), option->palette.color(QPalette::WindowText));
        drawOutline(*painter, *option, option->rect, 0);
    }
    if (control == CC_Slider) {
        const auto groove = proxy()->subControlRect(CC_Slider, option, SC_SliderGroove, widget);
        const auto handle = proxy()->subControlRect(CC_Slider, option, SC_SliderHandle, widget);
        drawOutline(*painter, *option, QRect(groove.left(), groove.center().y() - scaled(3), groove.width(), scaled(6)));
        painter->fillRect(handle.adjusted(scaled(2), scaled(2), -scaled(2), -scaled(2)), option->palette.color(QPalette::WindowText));
    }
}
