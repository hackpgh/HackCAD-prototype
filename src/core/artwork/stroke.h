/**
 * @file
 * How thin the thinnest line of artwork is (R-FEAT-028 C6).
 */
#pragma once

#include "core/artwork/outlines.h"

namespace core::artwork {

/** The narrowest place between two sides of a shape that face each other, in mm; 0 when there is none, or too much to look at. */
double thinnest(const Shapes &shapes);

} // namespace core::artwork
