/**
 * @file
 * The signs for the rules of a sketch.
 */
#pragma once

#include "renderer.h"

#include <QPointF>
#include <QString>

#include <vector>

/** A rule, and where its sign stands in the sketch. */
struct SketchMark {
    QString rule; ///< Such as `horizontal`, as the core calls it.
    render::Vec2 at;
};

/** A sign and its place in the view. */
struct SketchSign {
    QString rule;
    QPointF at; ///< What it stands beside.
};
/**
 * Adds the signs to a picture, SCR-SKETCH-01.E5. Each stands a little beside its place, and those of one place stand next to each other.
 * @param pixels how many pixels of the screen one of the window has
 */
void addSigns(render::View &view, const std::vector<SketchSign> &signs, double pixels);
