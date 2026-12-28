/**
 * @file
 * Small rings that mark places in the 3D view, as large at every zoom.
 */
#pragma once

#include "drawing.h"
#include "vec.h"

#include <memory>

class QColor;
class Viewport;
namespace render {
struct View;
}

/** Adds a ring around a place, that faces the eye; `radius` in points of the desktop at the interface scale. */
void addRing(render::Drawing &drawing, const Viewport &viewport, const render::Vec3 &at, double radius);
/** Adds lines to the picture, over the model; nothing for null. */
void addMarks(render::View &view, const std::shared_ptr<const render::Body> &marks, const QColor &colour, double width);
/** Likewise lines and rings that were just drawn. */
void addMarks(render::View &view, render::Drawing &marks, const QColor &colour, double width);
