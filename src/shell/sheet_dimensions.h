/**
 * @file
 * One dimension of a drawing sheet as the paper shows it (SCR-DRAW-01 E1, R-DRW-004): its strokes and label, whether a click is
 * on it, and its words for screen readers.
 */
#pragma once

#include <QColor>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>

#include <functional>

class QJsonValue;
class QPainter;

/** Where a point of the paper, in mm, is on the screen. */
using PaperToScreen = std::function<QPointF(const QPointF &)>;

/** The numbers of an array. */
QList<double> numbersIn(const QJsonValue &value);
/** A rectangle on paper in mm, y up, as the core gives it. */
QRectF paperRect(const QJsonValue &value);

/** How far a point is from a line between two points. */
double distanceToLine(const QPointF &from, const QPointF &to, const QPointF &point);

/**
 * Draws a dimension as the views `sheet` and `dimension_at` give it, always in the Standard style: thin lines, solid arrows and an
 * upright label 3.5 mm high (R-DRW-004 C5). @param perMm how many pixels a mm of paper takes @param marked with an exclamation
 * circle before the label, for one whose edge is gone
 */
void drawDimension(QPainter &painter, const QJsonObject &drawn, const PaperToScreen &at, double perMm, const QColor &colour, bool marked = false);

/** Draws the head of an arrow, 3 mm long, with the brush of the painter. @param way its direction, of length 1 */
void drawArrowHead(QPainter &painter, const QPointF &tip, const QPointF &way, const PaperToScreen &at);

/** Draws an exclamation circle on the left of a label, for something on the sheet that lost what it belongs to (S3). */
void drawWarningBeside(QPainter &painter, const QRectF &place, double perMm, const QColor &colour);

/** Sets the font of a text on a sheet that is this high, in mm. */
void setPaperFont(QPainter &painter, double height, double perMm);

/** Whether a point of the paper is on the label or a line of a dimension, or no farther than `reach` mm from them. */
bool isOnDimension(const QJsonObject &drawn, const QPointF &paper, double reach);

/** What a dimension measures, such as "width", "diameter" or "angle", by its view and the way it is measured. */
QString dimensionKind(const QJsonObject &dimension);

/** What its label says, on one line: the two values of a tolerance with a stroke between them. */
QString dimensionText(const QJsonObject &dimension);

/** Why a dimension is marked, such as "The edge this measured is gone" (S3); empty for one that was found again. */
QString dimensionMessage(const QJsonObject &dimension);

/** A dimension in words, such as "Dimension, 3 1/2 inches, width, top view" (SCR-DRAW-01 A1). @param inches the units of the project */
QString spokenDimension(const QJsonObject &dimension, bool inches);
