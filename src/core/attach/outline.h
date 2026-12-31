/**
 * @file
 * What a drawing tool can catch of the body that a sketch lies on (R-SKT-010 C13).
 */
#pragma once

#include "core/model.h"
#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <string>
#include <vector>

namespace core::attach {

/**
 * The edges of the flat face that a sketch lies on, as the body stood before the sketch, that have an end, a middle, a centre
 * or a place of their own within `reach` of one of `points`: lines, and then circles, arcs and
 * ellipses, on the plane of the sketch. Each is reference and construction geometry with its source, ready to be put into the
 * sketch under a new ID. Empty when the sketch lies on no face or has lost it. Curves of other forms are left out, as no point is
 * kept on them, and so are edges by whose name they would not be found again.
 */
std::vector<sketch::Entity> outline_of(const Model &model, const std::string &sketch, const std::vector<sketch::Vec> &points, double reach);

} // namespace core::attach
