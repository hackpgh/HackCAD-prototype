/**
 * @file
 * Small pictures of the shapes of a sketch.
 */
#pragma once

#include <QPixmap>
#include <QSize>

class QJsonArray;
class QPalette;

/**
 * The shapes of a sketch, as large as the picture allows, in the colours of the view: as lines of the open sketch, or dashed as a
 * reference to line up with. The size is that on the screen, with the interface scale in it; so is the margin around the shapes.
 */
QPixmap shapePicture(const QJsonArray &entities, bool isReference, const QSize &size, double margin, const QPalette &palette, double ratio);
