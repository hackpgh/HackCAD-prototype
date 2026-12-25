/**
 * @file
 * How the cut faces, the cutting lines and the circles of details are drawn on a sheet (R-DRW-006 C2, C3).
 */
#pragma once

#include "sheet_dimensions.h"

class QJsonArray;
class QJsonObject;
class QPainter;
class QPen;

/** Draws the hatching of the cut faces of a section, `cuts` of a view. @param at where a point of the paper is on the screen */
void drawHatching(QPainter &painter, const QJsonArray &cuts, const PaperToScreen &at, const QPen &pen);

/**
 * Draws where a section or a detail was taken, one of the `cuttings` of a view: the line with an arrow and the letter at each end, or
 * the circle with its letter. @param perMm how many pixels a mm of paper takes @param pen that of the line
 */
void drawCutting(QPainter &painter, const QJsonObject &cutting, const PaperToScreen &at, double perMm, const QPen &pen);
