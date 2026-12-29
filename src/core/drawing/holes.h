/**
 * @file
 * The holes of the bodies that a view shows, read off their round walls: those that hole steps made with what the steps say of
 * them, and the others, as a circle that was cut out makes (R-DRW-008, R-DRW-009).
 */
#pragma once

#include "core/drawing/dimension.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/sections.h"
#include "core/eval/steps.h"

#include <string>
#include <vector>

namespace core::drawing {

/** What the callout of the holes of a step says, without the count and with the depth: `⌀6.6 THRU ⌴⌀11 ↧6` (R-DRW-009 C1). */
Measured callout_of(const eval::Step &step);

/** Gives a callout the tolerances of the sizes of its hole step; the diameter of a thread shows none (R-MACH-002 C7). */
void take_tolerances(Measured &callout, const Feature &feature);

/** A hole in a body. */
struct Hole {
    std::string body; ///< Where in the bodies of the view it is, by the step that made that body.
    /** What it is found again by: the name of the place its step made it at, as `hole-1/point-2`, or the name of its wall. */
    std::string key;
    kernel::Vec3 at, axis;    ///< The point on its axis where it starts, and the way from there to its other end, of length 1.
    double length = 0;        ///< From its one end to the other, without the tip of a drill.
    bool open = false, open_beyond = false; ///< Whether it is open where it starts, and at its other end.
    double radius = 0;        ///< Of the drilled part.
    /** What it looks like from one of its ends: that of its largest circle, and its size as the callout has it, without the depth. */
    struct End {
        double widest = 0;
        Measured size;
    };
    End start, beyond;
    double thread = 0;        ///< The radius of its thread; 0 for a plain hole.
    double thread_length = 0; ///< From where it starts.
    bool modelled = false;    ///< The thread is part of the body, so the view shows it anyway.
    double slot = 0;          ///< How long a slotted hole is; 0 for a round one.
};

/** All holes of the bodies of a view; `threads_only` those with a thread. */
std::vector<Hole> holes_of(const Evaluated &evaluated, const Gathered &gathered, bool threads_only = false);

/** Whether some step of the model made threaded holes, so that views need not look for them otherwise. */
bool has_threads(const Evaluated &evaluated);

/** A hole that opens towards who looks at a view, square to it (R-DRW-008 C1). */
struct FacingHole {
    std::string key;
    kernel::Point2 at;       ///< Its middle, in mm of the model in the coordinates of the view.
    double widest = 0;       ///< How far its largest circle, or a slot, reaches from there.
    std::string kind;        ///< Its size and type, whatever the units: two holes with the same share a letter.
    double order = 0;        ///< What it is sorted by: its diameter, or that of its thread.
    Measured size;
    double slot = 0;
    bool through = false;
    double depth = 0;        ///< Of the full diameter; of the thread for a threaded hole.
};

/** Those of a view that stands at a place, by size, then from left to right and from bottom to top (C2). */
std::vector<FacingHole> facing(const std::vector<Hole> &holes, const Place &place);

/** What the column Size says of it, on one line. */
std::string size_text(const FacingHole &hole, const Display &display);

} // namespace core::drawing
