/**
 * @file
 * The tools Section and Detail of a drawing sheet (SCR-DRAW-01 I5, S5, R-DRW-006).
 */
#pragma once

#include "sheet_edges.h"
#include "sheet_paper.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QString>

#include <optional>

class DrawingPage;
class Project;

/**
 * Takes a section or a detail from a flat view of the open sheet with three clicks: two points of the cutting line, or the middle of a
 * circle and a point on it, and then where the new view goes. The line or the circle follows the pointer, with its letter and with
 * arrows that point the way the section will look. A point is put on a corner, or on the middle of a round edge, when the pointer is
 * near it, and then stays with it when the part changes; a line that is nearly level or upright becomes so. After the third click the
 * tool ends with the new view chosen.
 */
class SectionTool : public QObject, public SheetTool {
    Q_OBJECT
public:
    enum Kind { Section, Detail };

    SectionTool(Project &project, DrawingPage &page);

    /** Starts to take a section or a detail. */
    void start(Kind kind);
    /** Starts with the cutting line of the open sheet's `hiddenDepth`: only its place is still to be clicked (R-DRW-007 C2). */
    void startThrough(const QJsonObject &depth);
    /** Ends the tool; what is not placed is dropped. */
    void stop();
    /** Whether the tool is on. */
    bool isOn() const { return m_on; }
    /** What it takes. */
    Kind kind() const { return m_kind; }
    /** One step back: takes back the last point, or ends the tool when there is none. */
    void stepBack();
    /** What to do next, or why the last click did nothing. */
    QString hint() const;
    /** Whether the corners and edges to put a point on are known. */
    bool isReady() const { return m_edges.areKnown() && !m_edges.isRunning(); }
    /** The points that were clicked, in mm on paper: two when only the place is still to be clicked. */
    QList<QPointF> points() const;

    void hover(const QPointF &paper) override;
    void leave() override;
    void press(const QPointF &paper) override;
    void paint(QPainter &painter, const SheetPaper &paper) const override;

signals:
    /** isOn(), kind() or hint() is different. */
    void changed();

private:
    /** A point of the line or the circle. */
    struct Point {
        QPointF at;     ///< In mm on paper.
        QJsonObject on; ///< The corner or round edge it was put on; empty when none.
    };

    void turnOn(Kind kind);
    Point pointAt(const QPointF &paper) const;
    QString flatViewAt(const QPointF &paper);
    QJsonObject cuttingTo(const Point &end, const std::optional<QPointF> &place) const;
    void place(const QPointF &paper);
    void say(const QString &problem);

    Project &m_project;
    DrawingPage &m_page;
    bool m_on = false;
    Kind m_kind = Section;
    QString m_view; ///< The view it is taken from.
    QList<Point> m_points;
    std::optional<QPointF> m_pointer;
    QString m_problem;
    SheetEdges m_edges; ///< Last, so that its thread ends before the rest goes.
};
