#include "core/eval/model_cutouts.h"

#include "core/electronics/cutouts.h"
#include "core/electronics/modules.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/features/joint.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_cutouts {
namespace {

namespace electronics = core::electronics;
using electronics::Capped;
using electronics::CapShape;
using electronics::Cutouts;
using features::Named;
using kernel::Error;
using kernel::Failure;
using kernel::Point2;
using kernel::Result;

/** The outline of an opening around 0, its x axis along an arm of a cross. */
features::Region outline_of(const Capped &control, double clearance, const std::string &name) {
    features::Region region;
    region.name = name;
    const double half = (*control.cap.size + clearance) / 2;
    if (control.cap.shape == CapShape::round || control.cap.shape == CapShape::stick) {
        region.profile.outer = {kernel::Circle{{0, 0}, half}};
        region.pieces = {{name}};
        return region;
    }
    const double arm = (*control.cap.arm + clearance) / 2;
    std::vector<Point2> corners{{half, arm}, {-half, arm}, {-half, -arm}, {half, -arm}}; // of a window
    if (control.cap.shape == CapShape::cross)
        corners = {{half, -arm}, {half, arm}, {arm, arm}, {arm, half}, {-arm, half}, {-arm, arm}, {-half, arm}, {-half, -arm}, {-arm, -arm}, {-arm, -half}, {arm, -half}, {arm, -arm}};
    std::vector<std::string> sides;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        region.profile.outer.push_back(kernel::Line{corners[i], corners[(i + 1) % corners.size()]});
        sides.push_back(name + "-" + std::to_string(i + 1));
    }
    region.pieces = {std::move(sides)};
    return region;
}

/** What is cut along the axis of a control from one height on. */
Result<Named> tool(const Cutouts &all, const Capped &control, const std::string &name, double from, double length, double taper, const std::string &step) {
    auto region = outline_of(control, all.clearance, name);
    const double up = control.top ? 1 : -1, turn = control.turn * std::numbers::pi / 180;
    region.profile.plane = {.origin = kernel::applied(all.at, {control.at.x, control.at.y, up * from}),
                            .x_axis = kernel::turned_by(all.at, {std::cos(turn), std::sin(turn), 0}),
                            .normal = kernel::turned_by(all.at, {0, 0, up})};
    const auto extruded = features::extrude({region}, {.distance = length, .taper = taper}, step);
    if (!extruded)
        return extruded;
    auto made = *extruded;
    int corner = 0;
    for (auto &names : made.faces) // a taper that widens goes around the outer corners in a curve of its own
        if (names.empty())
            names.push_back(step + "/" + name + "-corner-" + std::to_string(++corner) + "/side");
    return made;
}

/** A piece in the frame of the board, in the project. */
features::joint::Piece there(features::joint::Piece piece, const kernel::Motion &at) {
    piece.from = kernel::applied(at, piece.from);
    piece.to = kernel::applied(at, piece.to);
    piece.u = kernel::turned_by(at, piece.u);
    piece.v = kernel::turned_by(at, piece.v);
    return piece;
}

} // namespace

void read(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    model_steps::take_body(step, feature.params, plan, part);
    const auto made = electronics::cutouts_of(model, feature);
    if (const auto *refused = std::get_if<core::Refusal>(&made)) {
        const auto *board = model_steps::text_of(feature.params, "board");
        return model_steps::refuse(step, board && electronics::step_named(model, *board) ? Error::bad_input : Error::lost_reference, refused->reason);
    }
    const auto &all = std::get<Cutouts>(made);
    step.references["openings"] = electronics::cutouts_text(all);
    model_library::take_motion(step, all.at);
}

Result<Solid> cut(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto *shell = model_steps::solid_of(inputs, model_steps::reference(step, "body"));
    if (!shell)
        return Failure{Error::lost_reference, "The part that the openings go into is not built before them."};
    auto read = electronics::cutouts_from(model_steps::reference(step, "openings"));
    if (!read)
        return Failure{Error::bad_input, "The openings cannot be read."};
    auto &all = *read;
    all.at = model_library::motion_of(step);
    const auto found = electronics::look(all, shell->shape);
    if (!found)
        return found.failure();
    if (const auto reason = electronics::impossible(all, *found))
        return Failure{Error::bad_input, *reason};
    Solid solid{shell->shape, shell->faces};
    const auto take_away = [&](const Result<Named> &one) -> std::optional<Failure> {
        if (!one)
            return one.failure();
        auto left = model_steps::cut_by(solid, *one);
        if (!left)
            return left.failure();
        solid = std::move(*left);
        return std::nullopt;
    };
    for (std::size_t i = 0; i < all.controls.size(); ++i) {
        const auto &control = all.controls[i];
        const auto &[state, inside, outside, curved, beside, above, touches, wall, nearest] = found->controls[i];
        if (state != electronics::CapFound::State::opening)
            continue;
        const double from = std::max(control.face, inside - 0.5);
        if (auto failed = take_away(tool(all, control, "control-" + control.id, from, outside + 1 - from, 0, step.id)))
            return *failed;
        if (all.chamfer > 0) // wider by 45 degrees up to the outside, and a little further
            if (auto failed = take_away(tool(all, control, "chamfer-" + control.id, outside - all.chamfer, all.chamfer + 0.5, -45, step.id)))
                return *failed;
    }
    for (std::size_t i = 0; i < all.openings.size(); ++i) {
        const auto &[port, on, notch] = all.openings[i];
        const auto &one = found->ports[i];
        if (!on || one.made.state != electronics::CasePort::State::opening)
            continue;
        if (auto failed = take_away(features::joint::solid_of(there(electronics::port_piece(port, one.from, one.to), all.at), step.id)))
            return *failed;
        if (notch)
            if (auto failed = take_away(electronics::notch_of(there(electronics::notch_piece(port, one.notch_from, one.notch_to), all.at), step.id)))
                return *failed;
    }
    solid.check = electronics::worth_a_look(all, *found);
    return solid;
}

} // namespace eval::model_cutouts
