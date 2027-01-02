/**
 * @file
 * Measures with numbers, as the pictures of things that somebody measures show them (DLG-LIB-03.E7, DLG-ELEC-08.E1).
 */
#pragma once

#include <QColor>
#include <QPalette>
#include <QPen>
#include <QPointF>

class QPainter;
class QWidget;

/** Draws the lines and the numbers in the colours of a widget. The measure to take next is thicker, and its number is filled. */
class NumberedMeasures {
public:
    /** Both must live longer. */
    NumberedMeasures(QPainter &painter, const QWidget &widget);

    /** The pen for an edge: dashes for one that nobody has measured yet. */
    QPen pen(bool isKnown, double width = 1.5) const;
    /** The pen of the line that leads to a number. */
    QPen leader(bool isNext, double width = 1.0) const;
    /** The number of a measure in a ring; filled with a second ring when it is the next one, so that it is not the colour alone. */
    void badge(const QPointF &at, int number, bool isNext);
    /** A measure between two points, with strokes at its ends and its number on it. */
    void measure(const QPointF &from, const QPointF &to, int number, bool isNext, double along = 0.5);
    /** How large the ring of a number is, from its middle. */
    double ring() const { return m_ring; }

private:
    QPainter &m_painter;
    const QPalette &m_palette;
    QColor m_line;
    double m_ring;
};
