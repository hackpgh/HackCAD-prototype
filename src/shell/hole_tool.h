/**
 * @file
 * The tool Hole table of a drawing sheet, and the point that a table is measured from (SCR-DRAW-01 E6, R-DRW-008).
 */
#pragma once

#include "sheet_edges.h"
#include "sheet_paper.h"

#include <QObject>
#include <QPointF>
#include <QString>

#include <optional>

class DrawingPage;
class Project;

/**
 * Places the hole table of the view that is clicked, or of the one that was chosen when the tool started, where the sheet has room,
 * and ends with the table chosen. For a table that is there, it takes the corner or the middle of a round edge that the table is
 * measured from (C3).
 */
class HoleTool : public QObject, public SheetTool {
    Q_OBJECT
public:
    HoleTool(Project &project, DrawingPage &page);

    /** Starts to place a table. @param view the view that was chosen, which gets it at once; empty when none was */
    void start(const QString &view);
    /** Starts to take the point 0,0 of a table. */
    void startOrigin(const QString &table);
    /** Ends the tool. */
    void stop();
    /** Whether the tool is on. */
    bool isOn() const { return m_on; }
    /** Whether it takes the point 0,0 of a table. */
    bool isForOrigin() const { return !m_table.isEmpty(); }
    /** What to do next, or why the last click did nothing. */
    QString hint() const;
    /** Whether the corners and edges to pick are known, when it needs them. */
    bool isReady() const { return !isForOrigin() || (m_edges.areKnown() && !m_edges.isRunning()); }

    void hover(const QPointF &paper) override;
    void leave() override;
    void press(const QPointF &paper) override;
    void paint(QPainter &painter, const SheetPaper &paper) const override;

signals:
    /** isOn() or hint() is different. */
    void changed();

private:
    void turnOn(const QString &table);
    std::optional<SheetEdge> pointAt(const QPointF &paper) const;
    void place(const QString &view);
    void chooseTableOf(const QString &view);
    void say(const QString &problem);

    Project &m_project;
    DrawingPage &m_page;
    bool m_on = false;
    QString m_sheet; ///< It is on.
    QString m_table; ///< Whose point 0,0 is picked; empty while a table is placed.
    QString m_view;  ///< The view of that table.
    std::optional<QPointF> m_pointer;
    QString m_problem;
    SheetEdges m_edges; ///< Last, so that its thread ends before the rest goes.
};
