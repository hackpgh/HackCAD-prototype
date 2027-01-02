/**
 * @file
 * The curves of a motion study over time, and the scrubber under them on the same scale (SCR-MOTION-01 E3, E4).
 */
#pragma once

#include "motion_run.h"

#include <QColor>
#include <QList>
#include <QPixmap>
#include <QString>
#include <QWidget>

class MotionPlayer;

/** What a curve shows. */
struct MotionCurve {
    QString name;
    MotionUnit unit;
    QList<double> times, values; ///< The values end where the movement ended.
    bool isBefore = false;       ///< Of the run before the last change.
};

/**
 * Curves over time with a cursor at the shown moment. They differ in colour and in the style of their line, and each has its name at its end
 * (R-MOT-008 C11, UXR-MOTION-002 C2). A click or a drag goes to a moment.
 */
class MotionGraph : public QWidget {
    Q_OBJECT
public:
    explicit MotionGraph(MotionPlayer &player, QWidget *parent = nullptr);

    /** Shows curves of a run that takes so many seconds; those of one that is out of date are grey. */
    void show(const QList<MotionCurve> &curves, double length, bool isOutOfDate);
    const QList<MotionCurve> &curves() const { return m_curves; }
    bool isGrey() const { return m_isGrey; }

    /** How the line of a curve is drawn: earlier ones are dashed, and no two of a run are alike. */
    QPen penOf(qsizetype curve) const;
    /** Where a moment is, in pixels from the left edge; the same for the scrubber. */
    double placeOf(double seconds) const;
    double momentAt(double x) const;
    /** What the curves of this run have at the shown moment, such as `Crank 90°`. */
    QString valuesNow() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** The scale is another one. */
    void scaleChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    /** The values of one unit: a scale of its own, on the left for the first and on the right for another. */
    struct Axis {
        MotionUnit unit;
        double low = 0, high = 1, step = 1; ///< As shown, in this unit.
    };
    void measure();
    void redraw();
    void drawCurves(QPainter &painter) const;
    void drawNames(QPainter &painter) const;
    double heightOf(const MotionCurve &curve, double value) const;
    const Axis &axisOf(const MotionCurve &curve) const;

    MotionPlayer &m_player;
    QList<MotionCurve> m_curves;
    QList<Axis> m_axes;
    double m_length = 0, m_left = 0, m_right = 0, m_names = 0; ///< The room beside the curves, and that for their names.
    bool m_isGrey = false;
    QPixmap m_drawn; ///< Everything but the cursor.
};

/** The line under the curves with its handle. The arrow keys move it, and a screen reader hears the time and the values (A1). */
class MotionScrubber : public QWidget {
    Q_OBJECT
public:
    MotionScrubber(MotionPlayer &player, MotionGraph &graph, QWidget *parent = nullptr);

    /** Such as `0.25 s, Crank 90°`. */
    QString spoken() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void tell();

    MotionPlayer &m_player;
    MotionGraph &m_graph;
};
