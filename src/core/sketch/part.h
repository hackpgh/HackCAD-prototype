/**
 * @file
 * The part of a sketch that a change concerns: what hangs together through rules.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <string>
#include <vector>

namespace sketch {

/** The spots of an entity that are points. Those of a spline are entities of their own. */
std::vector<Ref> points_of(const Entity &entity);

/** The entities that hang together with some of them through rules, those included, and the rules between them. */
Sketch hanging_on(const Sketch &sketch, const std::vector<std::string> &some);

/** Puts the numbers of the entities of a part back into the whole. */
void put_back(Sketch &sketch, const Sketch &part);

} // namespace sketch
