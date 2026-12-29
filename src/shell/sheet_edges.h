/**
 * @file
 * The edges and corners that a tool of a drawing sheet can pick (SCR-DRAW-01 I2, I5).
 */
#pragma once

#include "apart_reader.h"

#include <QColor>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QString>

#include <functional>
#include <optional>

class DrawingPage;
class Project;
class QPainter;
class SheetPaper;

/** The colour of what a tool picks and is about to add. */
inline const QColor SHEET_PICKED(0x1e, 0x6f, 0xd9);

/** An edge or a corner in a flat view of a sheet. */
struct SheetEdge {
    QString view, form;    ///< `line`, `circle`, `arc` or `point`.
    QList<double> numbers; ///< In mm on paper.
    QJsonObject of;        ///< How the core takes it.
};

/** Those of the open sheet, read beside the window. A tool holds it among its last members, as it does an ApartReader. */
class SheetEdges {
public:
    /** @param taken what follows when the edges were read */
    SheetEdges(Project &project, DrawingPage &page, std::function<void()> taken);

    /** Forgets what is known and reads the edges of the sheet that is open. */
    void start();
    /** Reads them again, as after a change; those known stay until then. */
    void read();
    /** What is being read is no longer wanted. */
    void cancel() { m_reading.cancel(); }
    /** The sheet they are of. */
    const QString &sheet() const { return m_sheet; }
    /** Whether they were read since start(). */
    bool areKnown() const { return m_areKnown; }
    /** Whether they are being read. */
    bool isRunning() const { return m_reading.isRunning(); }
    /** All of them. */
    const QList<SheetEdge> &items() const { return m_items; }
    /** The faces that a view shows from the side; `of` is all that the core says of one. */
    const QList<SheetEdge> &faces() const { return m_faces; }
    /** The one to pick at a point of the paper; empty when none is near. */
    std::optional<SheetEdge> at(const QPointF &paper) const;
    /** The face that is picked at a point of the paper: one that a view shows from the side, as a line or a circle. */
    std::optional<SheetEdge> faceAt(const QPointF &paper) const;
    /** The corner, or the round edge by its middle, that is near a point of the paper; its place is the first two numbers. @param view only of this view, when given */
    std::optional<SheetEdge> pointNear(const QPointF &paper, const QString &view) const;

private:
    void take(const QJsonObject &answer);

    DrawingPage &m_page;
    std::function<void()> m_taken;
    QString m_sheet;
    QList<SheetEdge> m_items, m_faces;
    bool m_areKnown = false;
    ApartReader m_reading; ///< Last, so that its thread ends before the rest goes.
};

/** Draws one over the sheet, this wide. */
void paintSheetEdge(QPainter &painter, const SheetPaper &paper, const SheetEdge &item, double width);
