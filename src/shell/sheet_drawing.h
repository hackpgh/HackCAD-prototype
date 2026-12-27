/**
 * @file
 * How a drawing sheet is drawn, the same on the paper of the window, in the preview of a PDF and in the PDF (SCR-DRAW-01 E1,
 * R-XCH-009): its border, title block, views, dimensions and hole tables, with widths, dashes and heights of words in mm.
 */
#pragma once

#include "sheet_dimensions.h"

#include <QColor>
#include <QJsonArray>
#include <QRectF>
#include <QSizeF>

class QJsonObject;
class QPainter;
class QPen;
class QString;

namespace sheet_colours {
inline constexpr QColor INK(0x1a, 0x1a, 0x1a), GONE(0x9a, 0x9a, 0x9a), AMBER(0xb2, 0x6a, 0x00);
} // namespace sheet_colours

/** What a view draws, as the core's view `sheet` gives it. */
struct ViewLines {
    QJsonArray lines, centres, cuts, cuttings, threads;
};
ViewLines viewLines(const QJsonObject &view);

/** The box of a view on paper in mm, y up; around its middle when it has no box. */
QRectF viewBox(const QJsonObject &view);

/** Where a rectangle on paper in mm, y up, is on the screen. */
QRectF rectOnScreen(const QRectF &paper, const PaperToScreen &at);

/** The pen of a style of a drawing at the size the paper is shown, with its width and dashes in mm. @param styles by name, as the core gives them */
QPen paperPen(const QJsonObject &styles, const QString &style, double perMm, const QColor &colour);

/** Draws a line, circle, arc, ellipse or curve of a drawing on paper with the pen of the painter. @param line its `form` and `numbers` */
void drawPaperLine(QPainter &painter, const QJsonObject &line, const PaperToScreen &at, double perMm);

/** Draws the border and the title block of a sheet. @param perMm how many pixels a mm of paper takes */
void drawSheetFrame(QPainter &painter, const QJsonObject &sheet, const PaperToScreen &at, double perMm);

/** Draws a view of a sheet with its words. @param drawn its lines, which may be older than the view when its part failed since */
void drawSheetView(QPainter &painter, const QJsonObject &sheet, const QJsonObject &view, const ViewLines &drawn, const PaperToScreen &at,
                   double perMm);

/** Draws everything an export carries of a sheet that was read with `exported`, with its upper left corner at 0, 0. */
void drawSheet(QPainter &painter, const QJsonObject &sheet, double perMm);

/** The size of the paper of a sheet, in mm. */
QSizeF paperSize(const QJsonObject &sheet);
