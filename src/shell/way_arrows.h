/**
 * @file
 * Arrows that show which ways a placed part can go (R-ASM-003, R-ASM-012).
 */
#pragma once

#include "ghosts.h"

namespace way_arrows {

/** The size of one pixel of the view in the assembly, in mm, at the place of the arrows: they are as large on the screen at any zoom. */
struct Scale {
    double pixel = 1;
};

/** Adds an arrow with two heads through the origin of `at`, along one of its directions; `beside` is across it, for the heads. */
void addSlide(render::Lines &lines, const render::Placement &at, const render::Vec3 &along, const render::Vec3 &beside, Scale scale);
/** Adds three quarters of a circle with a head, round the origin of `at`, from its direction x towards y. */
void addTurn(render::Lines &lines, const render::Placement &at, const render::Vec3 &x, const render::Vec3 &y, Scale scale);

} // namespace way_arrows
