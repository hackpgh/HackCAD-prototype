/**
 * @file
 * Qt's Fusion style at another size, and with lines that can be seen on black.
 */
#pragma once

#include <QProxyStyle>

/**
 * Draws the controls for an interface scale other than 100 %, and for high contrast. Fusion has sizes of its own for what is beside
 * the letters, such as the box of a choice or a scroll bar; they get the interface scale. Its lines are a little darker than the
 * ground, which is nothing on black; high contrast gets lines in the colour of the text (R-APP-026 C1, C5).
 */
class InterfaceStyle : public QProxyStyle {
    Q_OBJECT
public:
    /** Fusion at the interface scale there is, with or without the lines of high contrast. */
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
