/**
 * @file
 * The red warning triangle of the app.
 */
#pragma once

#include <QPointF>

class QPainter;
class QPalette;

/** How wide the triangle is, in units of the desktop at 100 %. */
inline constexpr double WARNING_SIGN = 18;

/** Draws a red triangle with an exclamation mark, whose lower left corner is here, scaled with the interface. */
void drawWarningSign(QPainter &painter, const QPointF &corner, const QPalette &palette);
