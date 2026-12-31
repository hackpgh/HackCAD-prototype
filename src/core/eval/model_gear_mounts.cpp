// The step of the holes for the motor of a pair of gears (R-MOT-005): the footprint of the motor, each hole of it made long so that the
// motor can be pushed until its teeth lie well in those of the other gear.
#include "core/attach/attachment.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_gears.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/kernel/history.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_gears {
namespace {

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::value;

/** How far, in mm, a cutter reaches beyond the faces that it goes through. */
constexpr double BEYOND = 0.1;

/** Where the motor stands in the axes of the body. */
kernel::Motion place_of(const Step &step) {
    kernel::Motion at;
    for (std::size_t i = 0; i < 9; ++i)
        at.turn[i] = value(step, "at" + std::to_string(i), i % 4 == 0 ? 1 : 0);
    at.shift = {value(step, "at9"), value(step, "at10"), value(step, "at11")};
    return at;
}

/** A round hole that was drawn out along the x axis, by as much to both sides. */
kernel::Outline slot(double diameter, double by) {
    const double r = diameter / 2;
    if (by <= 0)
        return {kernel::Circle{{0, 0}, r}};
    return {kernel::Line{{-by, -r}, {by, -r}}, kernel::Arc{{by, -r}, {by + r, 0}, {by, r}}, kernel::Line{{by, r}, {-by, r}},
            kernel::Arc{{-by, r}, {-by - r, 0}, {-by, -r}}};
}

/** What one hole of the motor cuts. */
kernel::Result<features::Named> cutter(const Step &step, const kernel::Motion &at, const library::PlacedCut &hole, std::size_t number) {
    const double turn = value(step, "slot") * std::numbers::pi / 180;
    const kernel::Profile profile{.outer = slot(hole.diameter, value(step, "movement")),
                                  .holes = {},
                                  .plane = {kernel::applied(at, {hole.at.x, hole.at.y, BEYOND}),
                                            kernel::turned_by(at, {std::cos(turn), std::sin(turn), 0}), kernel::turned_by(at, {0, 0, 1})}};
    const auto made = kernel::extrude_traced(profile, kernel::turned_by(at, {0, 0, -1}), value(step, "depth") + 2 * BEYOND);
    if (!made)
        return made.failure();
    features::Named named{made->shape, {}};
    for (std::size_t face = 1; face <= made->faces.size(); ++face)
        named.faces.push_back({step.id + "/cut-" + std::to_string(number) + "/face-" + std::to_string(face)});
    return named;
}

} // namespace

kernel::Result<Solid> mount(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!inputs.body)
        return Failure{Error::lost_reference, "There is no body to cut the holes for the motor into."};
    const auto part = model_library::part_of(step);
    if (!part)
        return part.failure();
    const auto cuts = model_footprints::cuts_of(step, *part);
    if (!cuts)
        return cuts.failure();
    const auto at = place_of(step);
    Solid solid = *inputs.body;
    std::size_t number = 0, missed = 0;
    for (const auto &hole : *cuts) {
        const auto tool = cutter(step, at, hole, ++number);
        if (!tool)
            return tool.failure();
        auto made = model_steps::cut_by(solid, *tool);
        if (made)
            solid = std::move(*made);
        else if (made.failure().error == Error::touches_nothing)
            ++missed;
        else
            return made.failure();
    }
    if (missed > 0)
        solid.check = missed == 1 ? std::string("1 hole for the motor misses the part.") : std::to_string(missed) + " holes for the motor miss the part.";
    return solid;
}

void read_mount(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto *of = model_steps::text_of(feature.params, "of");
    const auto motor = of ? core::attach::feature_of(model, *of) : nullptr;
    if (!motor || motor->type != "library_part")
        return model_steps::refuse(step, Error::lost_reference, "The motor that these holes are for is not there any longer. Delete them, or undo.");
    auto here = feature;
    for (const char *name : {"part", "size", "as"})
        if (const auto found = motor->params.find(name); found != motor->params.end())
            here.params.insert_or_assign(name, found->second);
    here.params.erase("joint"); // of the assembly, and not what a library part sits on
    model_library::take_part(step, here, model, plan);
    model_library::take_settings(step, *motor, model);
    step.references["of"] = motor->id;
    if (const auto *body = model_steps::text_of(feature.params, "body"))
        step.references["body"] = *body;
    model_footprints::take_gaps(step, model, part);
    if (value(step, "depth") <= 0 || value(step, "movement") < 0)
        model_steps::refuse(step, Error::bad_input, "The holes for a motor need a depth, and a movement that is not below 0");
}

} // namespace eval::model_gears
