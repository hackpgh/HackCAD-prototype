/**
 * @file
 * What the setups before a setup leave of the blank (R-CAM-040 C6): each of them is taken as cut along the paths that its operations
 * have, for nobody tells HackCAD what was really made. A job keeps none of it.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/cam/workpiece.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** An operation of a setup before that made the whole blank thinner, alone or as the last of several. */
struct Taken {
    std::string operation, setup; ///< Their names.
    double off = 0;               ///< In mm.
    std::vector<std::string> with = {}; ///< The others that it took, such as `Pocket 1 in setup A`.
};

/** Why nobody can say how thick the blank is in a setup, and between which thicknesses it is, in mm. */
struct Doubt {
    double least = 0, most = 0;
    std::string why = {};
};

/** The blank as a setup finds it. */
struct Remaining {
    /**
     * Its top is the highest that anything of it may be. With a doubt its underside is chosen so that no cut gets deeper than planned:
     * with the zero at the underside the blank counts as thick as it may be, otherwise as thin.
     */
    Box blank = {};
    Zero zero = {};                ///< That of the job; a picked point that was cut away lies below its old place.
    std::vector<Taken> taken = {}; ///< In the order of the cuts.
    std::optional<Doubt> doubt = {};

    Frame frame(const Setup &setup) const { return frame_of(blank, zero, setup.flip); }
};

/** Whether somebody does not wait for an answer any more; what comes back then means nothing. */
using Stop = std::function<bool()>;
bool never_stop();

/** What is left of a blank that holds its part when a setup of the job begins. */
Remaining remaining(const Model &model, const Job &job, const Box &whole, const Setup &setup, const Stop &stop = &never_stop);

/** What has to be cut before a setup, and how thick the blank is then or that it has to be measured; empty when nothing before it makes the blank thinner. */
std::string cut_first(const Remaining &left, Units units);

/** What a member has to know before a setup: `cut_first()`, a zero that was cut away, reliefs that stay uncut, and tabs that do not hold any more. */
std::vector<std::string> notes_of(const Model &model, const Job &job, const Box &whole, const Setup &setup, const Stop &stop = &never_stop);

/** The body of a job as it lies in one of its setups, in what is left of the blank there; nothing while it cannot be built or the blank does not hold it. */
std::optional<Workpiece> workpiece_in(const Model &model, const Job &job, const Setup &setup, const Stop &stop = &never_stop);

} // namespace core::cam
