/**
 * @file
 * Qt's Fusion style at another size, and with lines that can be seen.
 */
#pragma once

#include <QProxyStyle>

/**
 * Draws the controls at every interface scale and in every theme. Fusion has sizes of its own for what is beside the letters, such as
 * the box of a choice or a scroll bar; they get the interface scale. Its lines are only a little darker than the ground: boxes to tick
 * and fields get an outline that can be seen in every theme (R-APP-026 C8), and in high contrast, where the ground is black, all other
 * controls get lines in the colour of the text (C1, C5).
 */
class InterfaceStyle : public QProxyStyle {
    Q_OBJECT
public:
    /** Fusion at the interface scale there is, with the lines of high contrast on every control or not. */
    explicit InterfaceStyle(bool strongLines);

    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;
    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                            const QWidget *widget) const override;

private:
    bool m_strongLines;
    mutable bool m_asking = false; ///< While Fusion makes one size from another, which must not be scaled twice.
};
