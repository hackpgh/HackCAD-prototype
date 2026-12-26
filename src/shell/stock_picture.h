/**
 * @file
 * The pictures of lumber and sheet goods (SCR-WOOD-01 E1).
 */
#pragma once

#include "stock_facts.h"

#include <QColor>
#include <QPixmap>
#include <QSize>

/** The colour of a material, such as walnut; a plain wood for one that HackCAD does not know. */
QColor stockColour(const QString &material);

/** A stock lying in the light: a sheet wide and thin, a board long, with the lines of its grain. */
QPixmap stockPicture(const StockFacts &stock, QSize size, double ratio);
