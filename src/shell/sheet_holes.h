/**
 * @file
 * The hole tables of a drawing sheet with the tags beside their holes, as the core's view `sheet` gives them in `holeTables`
 * (SCR-DRAW-01 E6, R-DRW-008).
 */
#pragma once

#include "sheet_dimensions.h"

#include <QColor>
#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

class QPainter;

/** A table, or a row of it with its hole. */
struct TableHole {
    QString table{};
    QString hole{}; ///< The key of the row's hole; empty for the table as a whole.
    bool operator==(const TableHole &) const = default;
};

/** How a table is drawn on the paper of the window; in a file nothing is chosen. */
struct TableLook {
    QColor colour;
    QColor marks{};  ///< Of the marked row and hole, and of the frame of a chosen table.
    QString hole{};  ///< The row that is marked, with its hole on the view.
    bool isChosen = false;
};

/** Draws a table with its grid. @param at where a point of the table is, which may be dragged beside its place */
void drawHoleTable(QPainter &painter, const QJsonObject &table, const PaperToScreen &at, double perMm, const TableLook &look);
/** Draws the tags beside the holes and the mark 0,0 (C3, C5). @param at where a point of its view is, which may be dragged too */
void drawHoleTags(QPainter &painter, const QJsonObject &table, const PaperToScreen &at, double perMm, const TableLook &look);

/** The row of a table at a point of the paper, or the table itself on its head or its message; nothing beside it. */
std::optional<TableHole> tableAt(const QJsonObject &table, const QPointF &paper);
/** The row whose hole or tag on the view is at a point of the paper; nothing when none is. @param reach how far beside a small hole counts, in mm */
std::optional<TableHole> holeAt(const QJsonObject &table, const QPointF &paper, double reach);

/** The row of a hole in a table; empty when it has none. */
QJsonObject rowOf(const QJsonObject &table, const QString &hole);
/** What a table says instead of rows, or that its point 0,0 is gone; empty when it is fine. */
QString tableMessage(const QJsonObject &table);
/** What a screen reader says of a table, such as "Hole table, front view, 4 holes". */
QString spokenTable(const QJsonObject &table);
/** The same of a row: "Hole A1, x 10, y 50, M5×0.8, through". */
QString spokenRow(const QJsonObject &row, bool inches);
