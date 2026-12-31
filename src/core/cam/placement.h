/**
 * @file
 * Where the blank of a job lies around the body, whether the machine can reach all of it, and what the machine calls a point of the
 * model (R-CAM-002, R-CAM-003). All of it is worked out from the model each time; a job keeps none of it.
 */
#pragma once

#include "core/cam/job.h"
#include "core/eval/key.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <string_view>

namespace core::cam {

/** A box along the axes of the model, in mm. */
struct Box {
    kernel::Vec3 low, high;
    kernel::Vec3 size() const { return {high.x - low.x, high.y - low.y, high.z - low.z}; }
};

/** A body as it is now, or in `problem` why it cannot be cut. */
struct Cut {
    Box box = {};
    eval::Key key = {}; ///< Of its shape: another one for another shape.
    std::string problem = {};
};
Cut cut_of(const Model &model, const std::string &body);

/** The blank around its body, or in `problem` why it cannot be the blank. What could be worked out is there all the same. */
struct Placed {
    std::optional<Box> part = {};
    std::optional<Box> blank = {};
    eval::Key part_key = {};
    std::string problem = {};
};

/**
 * Lays a blank around a body. The box of the body grows by the margin in X and Y; a piece of stock lies centred below the body, with
 * its underside where that of the body is; another body is where it is.
 */
Placed place(const Model &model, const std::string &body, const Blank &blank);

/** The margin of a new job (R-CAM-002 C2): 12.7 mm in a project in inches, otherwise 10 mm. */
double usual_margin(Units units);

/** How far a machine moves in X and Y, in mm; nothing for what its profile does not say. */
struct Reach {
    std::optional<double> x = {}, y = {};
};
struct Machine;
/** That of a machine; nothing is known of a null one. */
Reach reach_of(const Machine *machine);

/** Whether a blank is within the reach of a machine. */
struct Fit {
    enum class State { fits, large, unknown };
    State state = State::unknown;
    std::string text = {}; ///< Of a blank that is too large: both sizes (R-CAM-002 C5).
};
Fit fit_of(const Box &blank, const Reach &reach, const std::string &machine, Units units);

/** The size in X and Y with the unit, such as `21 × 15 in`. */
std::string size_text(double x, double y, Units units);

/** How far a machine moves in X and Y, to one place: a profile in whole millimetres is meant as whole inches. */
std::string travel_text(double x, double y, Units units);

/** Why a work zero cannot be used with a blank: a picked point that is not on its surface; nothing when it can. */
std::optional<std::string> zero_problem(const Box &blank, const Zero &zero);

/** The machine's view of the model in one setup: its zero and its axes, in the model. */
struct Frame {
    kernel::Vec3 origin;
    kernel::Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};

    /** A point of the model as the machine is told it: X right, Y back and Z up from the zero (R-CAM-003 C3). */
    kernel::Vec3 in_machine(const kernel::Vec3 &point) const;
    /** The other way round. */
    kernel::Vec3 in_model(const kernel::Vec3 &point) const;
};

/** That of a setup. A corner is read on the blank as it lies in the setup; a picked point stays where it is on the blank. */
Frame frame_of(const Box &blank, const Zero &zero, std::string_view flip);

/** A box of a setup in the model: a setup turns by whole quarters, so it is a box there too. */
Box box_in_model(const Box &box, const Frame &frame);

} // namespace core::cam
