/**
 * @file
 * The tool Dimension of a drawing sheet (SCR-DRAW-01 I2, R-DRW-004).
 */
#pragma once

#include "apart_reader.h"
#include "sheet_edges.h"
#include "sheet_paper.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QString>

#include <optional>

class DrawingPage;
class Project;

/**
 * Picks edges and corners in the flat views of the open sheet and places what they measure: a click takes an edge, a second click in
 * the same view another one, and a click on free paper puts the label there (C1). The core says what can be picked and what it
 * measures, beside the window; the label follows the pointer. In an isometric view a click only says why not (C7). The same picks give
 * a dimension whose edge is gone another edge (C4).
 */
class DimensionTool : public QObject, public SheetTool {
    Q_OBJECT
public:
    DimensionTool(Project &project, DrawingPage &page);

    /** Starts to place new dimensions. */
    void start();
    /** Starts to pick another edge for this dimension, as the view `sheet` gives it; it ends when that is done. */
    void startRepair(const QJsonObject &dimension);
    /** Ends the tool; what is picked and not placed is dropped. */
    void stop();
    /** Whether the tool is on. */
    bool isOn() const { return m_on; }
    /** One step back: drops the picks, or ends the tool when there are none. */
    void stepBack();
    /** What to do next, or why the last click did nothing. */
    QString hint() const;
    /** Whether hint() is about something that went wrong. */
    bool hasProblem() const { return !m_problem.isEmpty(); }
    /** Whether the edges can be picked, and nothing is being measured. */
    bool isReady() const { return m_edges.areKnown() && !m_edges.isRunning() && !m_measuring.isRunning(); }

    void hover(const QPointF &paper) override;
    void leave() override;
    void press(const QPointF &paper) override;
    void paint(QPainter &painter, const SheetPaper &paper) const override;

signals:
    /** isOn(), hint() or hasProblem() is different. */
    void changed();

private:
    void turnOn();
    void takeEdges();
    void measure();
    void takeMeasured(const QJsonObject &answer);
    void place(const QPointF &paper);
    void pickOther(const SheetEdge &item);
    void follow();
    void say(const QString &problem);
    void drop();

    Project &m_project;
    DrawingPage &m_page;
    bool m_on = false;
    QList<SheetEdge> m_picks; ///< One or two, in one view.
    QJsonObject m_measured;  ///< What they measure: `dimension_of`; empty until it is known.
    QJsonObject m_drawn;     ///< The dimension at the pointer: `dimension_at`.
    std::optional<SheetEdge> m_lit;       ///< Under the pointer.
    std::optional<QPointF> m_pointer;
    std::optional<QPointF> m_early;       ///< A click before the edges were read.
    std::optional<QPointF> m_label;       ///< Where the label goes as soon as it is known what is measured.
    bool m_asksAgain = false;             ///< The core was busy when it was asked what the picks measure.
    QJsonObject m_repaired;  ///< The dimension that gets another edge; empty while new ones are placed.
    QJsonArray m_newOf;      ///< Its picks, of which those in m_wanted are still to come.
    QList<int> m_wanted;
    QString m_problem;
    SheetEdges m_edges;
    ApartReader m_measuring; ///< These last, so that their threads end before the rest goes.
};
