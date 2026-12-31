/**
 * @file
 * What the setups before a setup leave of the blank (R-CAM-040 C6): each of them is taken as cut, for nobody tells HackCAD what was
 * really made. A job keeps none of it.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/cam/workpiece.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** An operation of a setup before that made the whole blank thinner. */
struct Taken {
    std::string operation, setup; ///< Their names.
    double off = 0;               ///< In mm.
};

/** The blank as a setup finds it. */
struct Remaining {
    Box blank = {};
    Zero zero = {};                ///< That of the job; a picked point that was cut away lies below its old place.
    std::vector<Taken> taken = {}; ///< In the order of the cuts.

    Frame frame(const Setup &setup) const { return frame_of(blank, zero, setup.flip); }
};

/** What is left of a blank that holds its part when a setup of the job begins. */
Remaining remaining(const Model &model, const Job &job, const Box &whole, const Setup &setup);

/** What has to be cut before a setup, and how thick the blank is then; empty when nothing before it makes the blank thinner. */
std::string cut_first(const Remaining &left, Units units);

/** What a member has to know before a setup: `cut_first()`, a zero that was cut away, and tabs that do not hold any more. */
std::vector<std::string> notes_of(const Model &model, const Job &job, const Box &whole, const Setup &setup);

/** The body of a job as it lies in one of its setups, in what is left of the blank there; nothing while it cannot be built or the blank does not hold it. */
std::optional<Workpiece> workpiece_in(const Model &model, const Job &job, const Setup &setup);

} // namespace core::cam
