/**
 * @file
 * The ghosts of Revolve and Loft in the 3D view, as thin lines in space, and what they tell before the step is added: whether a
 * profile crosses its axis (SCR-MODEL-13 S2) and whether a loft folds back on itself. Knows nothing of windows.
 */
#pragma once

#include "drawing.h"
#include "vec.h"

#include <vector>

/** Outlines in the plane of a sketch, the outer one first. */
using Outlines = std::vector<std::vector<render::Vec2>>;

/** Whether an outline has points on both sides of the line through `from` and `to`, as the core finds it (profile_crosses_axis). */
bool crossesAxis(const Outlines &outlines, const render::Vec2 &from, const render::Vec2 &to);

/**
 * The lines of a revolve, before it is added: the profile turned about the axis at its start, its end and in between, about every
 * 90°, and the paths of some of its points. The axis runs from `from` to `to`; a positive angle turns right-handed about it, in
 * degrees, as the core turns it.
 */
std::vector<std::vector<render::Vec3>> revolveGhost(const render::Plane &plane, const Outlines &outlines, const render::Vec2 &from,
                                                    const render::Vec2 &to, double degrees);

/** The middle of an outline, in space: the average of its points. */
render::Vec3 middleOf(const render::Plane &plane, const std::vector<render::Vec2> &outline);

/**
 * Whether a loft through profiles with these middles, in this order, turns back on itself: from one profile to the next it goes
 * the other way than it came, as it does through heights 0, 60 and 30.
 */
bool foldsBack(const std::vector<render::Vec3> &middles);
