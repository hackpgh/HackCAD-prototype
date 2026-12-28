/**
 * @file
 * The picture of a router plate that is being measured (DLG-LIB-03.E7, R-LIB-016 C3).
 */
#pragma once

#include <QList>
#include <QPointF>
#include <QString>
#include <QWidget>

/**
 * Draws the plate from above and, below it, from the side, to scale. Each measure has its number, as the fields beside it; the one to
 * take next is filled. What is not measured yet has a usual size and dashes.
 */
class PlatePicture : public QWidget {
    Q_OBJECT
public:
    /** A screw hole, and whether it reaches over the edge of the plate. */
    struct Hole {
        QPointF at;
        bool outside = false;
    };
    /** What is known of the plate, in mm; 0 for a measure that is not there. */
    struct Shown {
        bool round = true;
        double diameter = 0, width = 0, height = 0, thickness = 0, hole = 0, opening = 0;
        double corner = -1; ///< Below 0 while it is not there, as 0 is a square corner.
        double circle = 0;  ///< The bolt circle, also when it was measured from edge to edge.
        int count = 4;
        bool byPlace = false, edgeToEdge = false;
        QList<Hole> holes;
        QString next;     ///< The measure to take next, as `measured_plate_answer` names it; empty for none.
        int nextHole = 0; ///< The hole whose place is next, from 1.
    };

    explicit PlatePicture(QWidget *parent = nullptr);

    void setPlate(const Shown &plate);
    const Shown &shown() const { return m_plate; }
    /** The number of a measure in the picture and on its field: from 1 on, in the order in which they are taken; 0 for none. */
    static int numberOf(const QString &measure, bool round);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Shown m_plate;
};
