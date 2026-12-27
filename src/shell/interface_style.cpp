#include "interface_style.h"

#include "interface_scale.h"

#include <QPainter>
#include <QPen>
#include <QScopedValueRollback>
#include <QStyleOption>
#include <QStyleOptionComplex>

namespace {

/** Draws the outline of a control over what Fusion drew, in the colour of its text. */
void drawOutline(QPainter &painter, const QStyleOption &option, const QRect &rect, double radius = 2) {
    const bool focused = option.state & QStyle::State_HasFocus, disabled = !(option.state & QStyle::State_Enabled);
    const double width = scaled(focused ? 2.0 : 1.0);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(option.palette.color(focused ? QPalette::Highlight : QPalette::WindowText), width,
                        disabled ? Qt::DotLine : Qt::SolidLine));
    const double in = width / 2;
    painter.drawRoundedRect(QRectF(rect).adjusted(in, in, -in, -in), scaled(radius), scaled(radius));
    painter.restore();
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
    if (!m_strongLines)
        return;
    switch (element) {
    case PE_FrameLineEdit:
    case PE_FrameMenu:
    case PE_FrameGroupBox:
    case PE_FrameTabWidget:
    case PE_IndicatorCheckBox:
    case PE_PanelButtonCommand:
    case PE_PanelTipLabel:
        drawOutline(*painter, *option, option->rect);
        break;
    case PE_Frame:
        drawOutline(*painter, *option, option->rect, 0);
        break;
    case PE_IndicatorRadioButton:
        drawOutline(*painter, *option, option->rect, option->rect.height() / 2.0 / interfaceScale());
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
    if (!m_strongLines)
        return;
    if (control == CC_ComboBox)
        drawOutline(*painter, *option, option->rect);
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
