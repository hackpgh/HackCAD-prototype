/**
 * @file
 * The symbols of faces on a drawing sheet, as the core's view `sheet` gives them in `symbols`: finish symbols, datums and the frames
 * of geometric tolerances (SCR-DRAW-01 E4, E8, R-DRW-010 C4, R-DRW-011).
 */
#pragma once

#include "sheet_dimensions.h"

#include <QColor>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>
#include <QString>

class QPainter;

/** Whether a symbol is the frame of a geometric tolerance, which the member places; the others keep to their faces. */
bool isFrame(const QJsonObject &symbol);
/** Whether a symbol is right; a frame is not when its face or a datum is gone (R-DRW-011 C6). */
bool isRight(const QJsonObject &symbol);
/** The letter of the datum that a frame names and no face has now; empty unless that is what is wrong. */
QString missingDatum(const QJsonObject &symbol);

/**
 * Draws a symbol. A line that leads from it to its face ends there also while one of the two is dragged.
 * @param at where a point of the symbol is @param atFace where a point of its view is
 */
void drawSheetSymbol(QPainter &painter, const QJsonObject &symbol, const PaperToScreen &at, const PaperToScreen &atFace, double perMm, const QColor &colour);
/** Draws which standards the symbols follow, in small letters. */
void drawSymbolNotes(QPainter &painter, const QJsonArray &notes, const PaperToScreen &at, double perMm);
/** Whether a point of the paper is on a symbol or its line, or no farther than `reach` mm from them. */
bool isOnSymbol(const QJsonObject &symbol, const QPointF &paper, double reach);

/** Draws the lines, circles and filled triangles of `ink` with the pen and in the colour given. */
void drawInk(QPainter &painter, const QJsonObject &ink, const PaperToScreen &at, double perMm, const QPen &pen);

/** The name of a characteristic, such as "Flatness" for `flatness`. */
QString characteristicName(const QString &id);
/** What a symbol says, such as "Ra 3.2", "Datum A" or "Position ⌀0.1 to A, B". */
QString symbolText(const QJsonObject &symbol);
/** What is wrong with it; empty when nothing is. */
QString symbolMessage(const QJsonObject &symbol);
/** A symbol in words, such as "Finish symbol, Ra 3.2, front view" (SCR-DRAW-01 A1). */
QString spokenSymbol(const QJsonObject &symbol);
