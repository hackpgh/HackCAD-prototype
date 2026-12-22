/**
 * @file
 * The steps of snap fits (R-FEAT-030): cantilever hooks on one body and the catches for them in the other.
 *
 * Both halves are laid out from the body with the catches, as it was before the snap fit: the side where it is open, the two
 * walls along its longer side, and on them the hooks, evenly spread, half on each wall. A hook is an arm as thick as
 * `thickness`, `clearance` from the wall, long enough that bending it by `overlap` strains it no more than `strain` per cent
 * (1.5 · thickness · overlap / length² for a cantilever of even section), with a barb that reaches `overlap` into the wall and
 * a ramp of 30° below it that pushes the arm in as the bodies go together. The catch is a pocket in the wall, `clearance`
 * larger than the barb on every side but the holding face, which the barb's holding face touches.
 */
#include "core/eval/model_flex.h"

#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/kernel/motion.h"
#include "core/kernel/thread.h"
#include "core/model.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_flex {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::Point2;
using kernel::Vec3;
using model_steps::minus;
using model_steps::plus;
using model_steps::reference;
using model_steps::times;
using model_steps::value;

/** The most snap fits of one feature. */
constexpr double MOST = 12;

/** Where a hook goes: on the inner face of a wall, in the plane of the opening, in the middle of the hook. */
struct Spot {
    Vec3 base;
    Vec3 inward;  ///< From the wall into the body.
    double wall;  ///< How thick the wall is there.
    double depth; ///< How far the body is open below the hook, from the opening.
};

/** How the snap fits of a body lie. */
struct Layout {
    int axis = 2;       ///< Of the opening.
    double sign = 1;    ///< Which end of that axis is open.
    double plane = 0;   ///< Where the opening is along it.
    Vec3 into;          ///< From the opening into the body.
    std::vector<Spot> spots;
};

/** The sizes of one hook, as given and as worked out. */
struct Sizes {
    double width, thickness, overlap, clearance, nozzle, strain;
    /** The length of the arm, from the opening to the holding face, rounded up to 0.01 mm. */
    double length(double reach) const { return std::ceil(std::sqrt(1.5 * thickness * reach / (strain / 100)) * 100 - 1e-6) / 100; }
    /** The rise of the ramp below the barb: 30° from the arm. */
    double ramp(double reach) const { return std::sqrt(3.0) * (reach + clearance); }
    /** How deep the body must be open for a hook with this overlap and its catch. */
    double needs(double reach) const { return length(reach) + nozzle + ramp(reach) + 2 * clearance; }
};

Sizes sizes_of(const Step &step) {
    return {value(step, "width", 8),      value(step, "thickness", 1.6), value(step, "overlap", 0.8),
            value(step, "clearance", 0.2), value(step, "nozzle", 0.4),   value(step, "strain", 2)};
}

const char *const HOLLOW = "A snap fit needs a hollow body that is open towards the other: shell it first.";

/** The pieces of a line in the material of a shape: where it goes in and out, from its start. */
kernel::Result<std::vector<double>> sorted_crossings(const kernel::Shape &shape, const Vec3 &from, const Vec3 &way) {
    auto found = kernel::crossings(shape, from, way);
    if (!found)
        return found.failure();
    auto values = *found;
    std::sort(values.begin(), values.end());
    return values;
}

/** The open side of a body, and its walls along the longer side with the places of `count` hooks. */
kernel::Result<Layout> layout(const kernel::Shape &held, const Sizes &size, int count) {
    const auto box = kernel::bounding_box(held);
    if (!box)
        return box.failure();
    const Vec3 middle = times(plus(box->low, box->high), 0.5);
    Layout found;
    double deepest = 0.01;
    for (int k = 0; k < 3; ++k)
        for (const double sign : {-1.0, 1.0}) {
            const double face = along(sign > 0 ? box->high : box->low, k);
            const auto hit = first_hit(held, with(middle, k, face + sign), axis(k, -sign));
            if (!hit)
                return hit.failure();
            if (*hit && **hit - 1 > deepest) {
                deepest = **hit - 1;
                found.axis = k;
                found.sign = sign;
                found.plane = face;
            }
        }
    if (deepest <= 0.01)
        return Failure{Error::bad_input, HOLLOW};
    found.into = axis(found.axis, -found.sign);
    const int a = (found.axis + 1) % 3, b = (found.axis + 2) % 3;
    const auto extent = [&](int k) { return along(box->high, k) - along(box->low, k); };
    const int length_axis = extent(a) >= extent(b) ? a : b, across = length_axis == a ? b : a;
    const double probe = std::min(0.5, deepest / 2);
    const Vec3 level = with(middle, found.axis, found.plane - found.sign * probe);
    // The room along the walls, between the inner faces of the ends.
    const auto ends = sorted_crossings(held, with(level, length_axis, along(box->low, length_axis) - 1), axis(length_axis));
    if (!ends)
        return ends.failure();
    if (ends->size() < 3)
        return Failure{Error::bad_input, HOLLOW};
    const double from = along(box->low, length_axis) - 1 + (*ends)[1], to = along(box->low, length_axis) - 1 + (*ends)[2];
    for (const double side : {-1.0, 1.0}) {
        const int here = side < 0 ? (count + 1) / 2 : count / 2;
        if (here == 0)
            continue;
        if ((to - from) / here < size.width + 2 * size.clearance)
            return Failure{Error::bad_input, std::to_string(here) + " snap fits " + features::number_text(size.width) +
                                                 " mm wide do not fit along a wall of " + features::number_text(to - from) + " mm."};
        const double outside = along(side < 0 ? box->low : box->high, across) + side;
        const auto wall = sorted_crossings(held, with(level, across, outside), axis(across, -side));
        if (!wall)
            return wall.failure();
        if (wall->size() < 2)
            return Failure{Error::bad_input, HOLLOW};
        const double inner = outside - side * (*wall)[1], thick = (*wall)[1] - (*wall)[0];
        for (int i = 0; i < here; ++i) {
            const double at = from + (i + 0.5) * (to - from) / here;
            Spot spot{with(with(with(middle, found.axis, found.plane), across, inner), length_axis, at), axis(across, -side), thick, 0};
            const auto down = first_hit(held, minus(plus(spot.base, times(spot.inward, size.clearance + size.thickness / 2)), found.into),
                                        found.into);
            if (!down)
                return down.failure();
            spot.depth = *down ? **down - 1 : extent(found.axis);
            found.spots.push_back(spot);
        }
    }
    return found;
}

/** The overlap, in steps of 0.1 mm, that is the largest to fit `depth`; nothing when none does. */
std::optional<double> overlap_that_fits(const Sizes &size, double depth) {
    for (int tenths = static_cast<int>(std::floor(size.overlap * 10 + 1e-9)); tenths >= 1; --tenths)
        if (size.needs(tenths / 10.0) <= depth + 1e-9)
            return tenths / 10.0;
    return std::nullopt;
}

/** Why hooks of these sizes cannot be made at these places; nothing when they can. */
std::optional<Failure> misfit(const Sizes &size, const Layout &where) {
    for (const auto &spot : where.spots) {
        if (size.overlap + size.clearance > spot.wall - size.nozzle + 1e-9)
            return Failure{Error::bad_input,
                           "The wall is " + features::number_text(spot.wall) + " mm thick: an overlap of " + features::number_text(size.overlap) +
                               " mm and its clearance leave less than the nozzle (" + features::number_text(size.nozzle) + " mm) of it.",
                           std::max(0.0, spot.wall - size.nozzle - size.clearance)};
        if (size.needs(size.overlap) > spot.depth + 1e-9) {
            const auto fits = overlap_that_fits(size, spot.depth);
            if (!fits)
                return Failure{Error::bad_input, "The body is " + features::number_text(spot.depth) +
                                                     " mm deep: too low for a snap fit " + features::number_text(size.thickness) + " mm thick."};
            return Failure{Error::bad_input,
                           "The body is " + features::number_text(spot.depth) + " mm deep: too low for an overlap of " +
                               features::number_text(size.overlap) + " mm. An overlap of " + features::number_text(*fits) + " mm fits.",
                           *fits};
        }
    }
    return std::nullopt;
}

/** A hook at a spot: its outline from the arm in the other body down to the tip, across the wall and along the opening. */
kernel::Result<features::Named> hook(const Sizes &size, const Layout &where, const Spot &spot, double root, const std::string &id,
                                     const std::string &parts) {
    const double c = size.clearance, t = size.thickness, y = size.overlap, length = size.length(y), f = size.nozzle,
                 r = size.ramp(y);
    const std::vector<Point2> points{{c + t, -root},       {c + t, length + f + r}, {c, length + f + r}, {-y, length + f},
                                     {-y, length},        {c, length},             {c, -root}};
    const auto across = cross(spot.inward, where.into);
    return slab(polygon(points), minus(spot.base, times(across, size.width / 2)), spot.inward, where.into, size.width, id, parts,
                {"back", "tip", "ramp", "barb", "hold", "front", "root"});
}

/** The catch for the hook at a spot: a pocket in the wall, larger by the clearance but at its holding face. */
kernel::Result<features::Named> pocket(const Sizes &size, const Layout &where, const Spot &spot, const std::string &id,
                                       const std::string &parts) {
    const double c = size.clearance, y = size.overlap, length = size.length(y), f = size.nozzle, root3 = std::sqrt(3.0);
    // The ramp of the hook moved out by the clearance (its outside faces (-√3/2, 1/2)): where it meets the back and the mouth.
    const double back = length + f + (2 - root3) * c, mouth = length + f + size.ramp(y) + 2 * c;
    const std::vector<Point2> points{{c, length}, {-y - c, length}, {-y - c, back}, {c, mouth}};
    const auto across = cross(spot.inward, where.into);
    return slab(polygon(points), minus(spot.base, times(across, size.width / 2 + c)), spot.inward, where.into, size.width + 2 * c, id, parts,
                {"hold", "back", "ramp", "mouth"});
}

} // namespace

kernel::Result<Solid> snap_fit(const Inputs &in) {
    const auto &step = in.step;
    if (!in.body)
        return Failure{Error::bad_input, "There is no body before it."};
    const bool hooks = reference(step, "side") != "catch";
    const Solid *held = hooks ? model_steps::solid_of(in, reference(step, "catch"), reference(step, "catchAfter")) : in.body;
    if (!held)
        return Failure{Error::lost_reference, "The body with the catches is not there."};
    const auto size = sizes_of(step);
    const double number = value(step, "number", 2);
    if (number < 1 || number > MOST || number != std::floor(number))
        return Failure{Error::bad_count, "A snap fit has from 1 to 12 hooks."};
    if (!(size.width > 0) || !(size.thickness >= size.nozzle - 1e-9) || !(size.overlap > 0) || !(size.clearance >= 0) || !(size.strain > 0))
        return Failure{Error::bad_input, "A hook needs a width and an overlap above 0, and a thickness of at least the nozzle (" +
                                             features::number_text(size.nozzle) + " mm)."};
    const auto where = layout(held->shape, size, static_cast<int>(number));
    if (!where)
        return where.failure();
    if (auto wrong = misfit(size, *where))
        return *wrong;
    double root = 0;
    if (hooks) {
        const auto box = kernel::bounding_box(in.body->shape);
        if (!box)
            return box.failure();
        const double face_at = along(where->sign > 0 ? box->low : box->high, where->axis);
        if (std::abs(face_at - where->plane) > 0.01)
            return Failure{Error::bad_input, "The body with the hooks must sit on the opening of the body with the catches."};
        root = std::min(0.5, (along(box->high, where->axis) - along(box->low, where->axis)) / 2);
    }
    std::optional<features::Named> tools;
    for (std::size_t i = 0; i < where->spots.size(); ++i) {
        const auto parts = (hooks ? "hook" : "catch") + std::to_string(i + 1);
        auto tool = hooks ? hook(size, *where, where->spots[i], root, step.id, parts) : pocket(size, *where, where->spots[i], step.id, parts);
        if (!tool)
            return tool.failure();
        if (auto failed = model_steps::join_into(tools, std::move(*tool)))
            return *failed;
    }
    if (!tools)
        return *in.body;
    if (!hooks)
        return model_steps::cut_by(*in.body, *tools);
    auto made = joined(*in.body, *tools);
    if (made && kernel::solid_count(made->shape) > 1)
        return Failure{Error::bad_input, "A hook does not reach the body with the hooks: it must cover the walls of the other."};
    return made;
}

void read_snap_fit(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view) {
    take_two(step, feature.params, "hook", "catch", plan);
    if (step.problem)
        return;
    const auto held = step.uses.front();
    step.references["catch"] = held;
    step.references["side"] = "hook";
    if (auto after = model_steps::last_before(plan, model, held, feature); !after.empty()) {
        step.references["catchAfter"] = after;
        step.after.push_back(std::move(after));
    }
    from_printer(step, model, "clearance", "slip", 0.2); // R-FEAT-030 C2: the printer's slip fit
    from_printer(step, model, "nozzle", "nozzle", 0.4);
}

void place_snap_fit(Plan &plan, Step step, std::string_view part) {
    const auto hooks = reference(step, "body"), held = reference(step, "catch");
    if (held.empty())
        return onto_body(plan, std::move(step), part);
    Step catches = step;
    catches.references["body"] = held;
    catches.references["side"] = "catch";
    catches.uses.clear();
    catches.after.clear();
    onto_body(plan, std::move(step), part);
    onto_body(plan, std::move(catches), part);
    put_before(plan, hooks, {held});
}

} // namespace eval::model_flex
