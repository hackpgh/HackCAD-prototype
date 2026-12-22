/**
 * @file
 * The steps of living hinges (R-FEAT-031) and zigzag springs (R-FEAT-032): both join a second body to the first through a part
 * that bends, printed in place.
 *
 * A hinge is a strip on the bed across the gap between two bodies side by side, `thickness` thick, rounded into both with the
 * thickness as radius, along all they have side by side or `width` of it. A spring is a zigzag of 2 · `turns` bars from the
 * moving body to the fixed one along the way it travels, each `thickness` thick and across the moving body's longer side,
 * linked at alternate ends and spread over the room between them; shown compressed, the moving body is moved by `travel`.
 */
#include "core/eval/model_flex.h"

#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/kernel/motion.h"
#include "core/model.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_flex {
namespace {

using features::number_text;
using kernel::Error;
using kernel::Failure;
using kernel::Point2;
using kernel::Vec3;
using model_steps::plus;
using model_steps::reference;
using model_steps::text_of;
using model_steps::times;
using model_steps::value;

/** The most turns of a spring. */
constexpr double MOST_TURNS = 50;

/** The second body of a step: the one it joins to its body. */
const Solid *second_of(const Inputs &in) { return in.others.empty() ? nullptr : in.others.front(); }

/** A body joined to the other, which must make one solid. */
kernel::Result<Solid> one_body(kernel::Result<Solid> so_far, const Solid &other, const char *apart) {
    if (!so_far)
        return so_far;
    const auto made = joined(*so_far, features::Named{other.shape, other.faces});
    if (!made)
        return made;
    if (kernel::solid_count(made->shape) > 1)
        return Failure{Error::bodies_do_not_touch, apart};
    Solid one = *made;
    one.tolerance = std::max(one.tolerance, other.tolerance);
    return one;
}

/** Where a piece of width runs along an axis from `lo`, given which way the extrude goes: its start. */
double start_of(const Vec3 &way, int index, double lo, double width) { return along(way, index) > 0 ? lo : lo + width; }

/** The outline of a zigzag of `bars` bars `thick` thick and `length` long in (along the bars, across them), `room` deep. */
kernel::Outline zigzag(int bars, double thick, double length, double room) {
    const double step = thick + (room - bars * thick) / (bars - 1);
    std::vector<Point2> points{{0, 0}, {length, 0}};
    for (int j = 0; j + 1 < bars; ++j) // the gaps open on this side: those linked at the other end
        if (j % 2 == 1)
            points.insert(points.end(), {{length, j * step + thick}, {thick, j * step + thick}, {thick, (j + 1) * step}, {length, (j + 1) * step}});
    points.insert(points.end(), {{length, room}, {0, room}});
    for (int j = bars - 2; j >= 0; --j)
        if (j % 2 == 0)
            points.insert(points.end(),
                          {{0, (j + 1) * step}, {length - thick, (j + 1) * step}, {length - thick, j * step + thick}, {0, j * step + thick}});
    return polygon(points);
}

/** The axis and way of a direction such as `-z`; nothing for another text. */
std::optional<std::pair<int, double>> direction_of(const std::string &text) {
    if (text.size() == 2 && (text[0] == '-' || text[0] == '+') && text[1] >= 'x' && text[1] <= 'z')
        return std::pair<int, double>{text[1] - 'x', text[0] == '-' ? -1.0 : 1.0};
    return std::nullopt;
}

} // namespace

kernel::Result<Solid> living_hinge(const Inputs &in) {
    const auto &step = in.step;
    const auto *other = second_of(in);
    if (!in.body || !other)
        return Failure{Error::lost_reference, "A body that the hinge joins is not there."};
    const double thick = value(step, "thickness", 0.5), nozzle = value(step, "nozzle", 0.4);
    if (thick < nozzle - 1e-9) // R-FEAT-031 C3
        return Failure{Error::bad_input, "Thinnest this printer can make is " + number_text(nozzle) + " mm.", nozzle};
    const auto first = kernel::bounding_box(in.body->shape), second = kernel::bounding_box(other->shape);
    if (!first)
        return first.failure();
    if (!second)
        return second.failure();
    // The axis on the bed across the gap, and the one along it.
    int across = -1;
    for (int k = 0; k < 2; ++k) {
        const double gap = std::max(along(second->low, k) - along(first->high, k), along(first->low, k) - along(second->high, k));
        const int other_axis = 1 - k;
        const double beside = std::min(along(first->high, other_axis), along(second->high, other_axis)) -
                              std::max(along(first->low, other_axis), along(second->low, other_axis));
        if (gap > 1e-6 && beside > 1e-6)
            across = k;
    }
    if (across < 0)
        return Failure{Error::bad_input, "A living hinge joins two bodies side by side on the bed, with a gap between them."};
    const int length_axis = 1 - across;
    const bool first_low = along(first->high, across) < along(second->low, across);
    const double a = along(first_low ? first->high : second->high, across), b = along(first_low ? second->low : first->low, across);
    if (b - a < 3.2 * thick - 1e-9) // R-FEAT-031 C4
        return Failure{Error::bad_input, "The gap must be at least " + number_text(3.2 * thick) + " mm for the hinge to fold shut.", 3.2 * thick};
    const double lo = std::max(along(first->low, length_axis), along(second->low, length_axis)),
                 hi = std::min(along(first->high, length_axis), along(second->high, length_axis));
    const double given = value(step, "width"), width = given > 0 ? std::min(given, hi - lo) : hi - lo;
    const double z0 = std::max(first->low.z, second->low.z), t = thick, bend = t * std::sqrt(0.5);
    const kernel::Outline outline{kernel::Line{{a, z0}, {b, z0}},
                                  kernel::Line{{b, z0}, {b, z0 + 2 * t}},
                                  kernel::Arc{{b, z0 + 2 * t}, {b - t + bend, z0 + 2 * t - bend}, {b - t, z0 + t}},
                                  kernel::Line{{b - t, z0 + t}, {a + t, z0 + t}},
                                  kernel::Arc{{a + t, z0 + t}, {a + t - bend, z0 + 2 * t - bend}, {a, z0 + 2 * t}},
                                  kernel::Line{{a, z0 + 2 * t}, {a, z0}}};
    const auto u = axis(across), v = axis(2), way = cross(u, v);
    const auto strip = slab(outline, with({}, length_axis, start_of(way, length_axis, (lo + hi - width) / 2, width)), u, v, width, step.id,
                            "strip", {"bottom", "end2", "root2", "top", "root1", "end1"});
    if (!strip)
        return strip.failure();
    return one_body(joined(*in.body, *strip), *other, "The strip does not join the two bodies.");
}

void read_living_hinge(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view) {
    take_two(step, feature.params, "first", "second", plan);
    from_printer(step, model, "nozzle", "nozzle", 0.4);
    if (!step.values.contains("thickness"))
        step.values["thickness"] = 0.5; // R-FEAT-031: an assumed default
}

kernel::Result<Solid> spring(const Inputs &in) {
    const auto &step = in.step;
    const auto *moving = second_of(in);
    if (!in.body || !moving)
        return Failure{Error::lost_reference, "A body that the spring joins is not there."};
    const double turns = value(step, "turns", 4), travel = value(step, "travel"), thick = value(step, "thickness", 0.8),
                 clearance = value(step, "clearance", 0.4), nozzle = value(step, "nozzle", 0.4), wide = value(step, "width", 10);
    if (turns < 1 || turns > MOST_TURNS || turns != std::floor(turns))
        return Failure{Error::bad_count, "A spring has from 1 to 50 turns."};
    if (thick < nozzle - 1e-9)
        return Failure{Error::bad_input, "Thinnest this printer can make is " + number_text(nozzle) + " mm.", nozzle};
    if (!(travel > 0) || !(clearance > 0) || !(wide > 0))
        return Failure{Error::bad_input, "A spring needs a travel, a clearance and a width above 0."};
    const auto direction = direction_of(reference(step, "direction"));
    if (!direction)
        return Failure{Error::bad_input, "A spring moves along x, y or z: -x, +x, -y, +y, -z or +z."};
    const auto [k, sign] = *direction;
    const auto d = axis(k, sign);
    const auto box = kernel::bounding_box(moving->shape);
    if (!box)
        return box.failure();
    const double face = along(sign < 0 ? box->low : box->high, k);
    const auto middle = times(plus(box->low, box->high), 0.5);
    const auto hit = first_hit(in.body->shape, with(middle, k, face), d);
    if (!hit)
        return hit.failure();
    if (!*hit)
        return Failure{Error::bad_input, "Nothing of the fixed body is in the way of the moving one."};
    const int bars = 2 * static_cast<int>(turns);
    const double room = **hit, needed = travel + bars * thick + (bars - 1) * clearance;
    if (room < needed - 1e-9) // R-FEAT-032 C4
        return Failure{Error::bad_input, "The spring needs " + number_text(needed - room) + " mm more room for this travel.", needed - room};
    const auto apart = kernel::gap(moving->shape, in.body->shape);
    if (!apart)
        return apart.failure();
    if (*apart < clearance - 1e-6) // R-FEAT-032 C3
        return Failure{Error::bad_input, "The moving body is closer than " + number_text(clearance) + " mm to the fixed one.", *apart};
    const bool compressed = reference(step, "shown") == "compressed";
    const double moved = compressed ? travel : 0;
    const int a = (k + 1) % 3, b = (k + 2) % 3;
    const auto extent = [&](int i) { return along(box->high, i) - along(box->low, i); };
    const int bar_axis = extent(a) >= extent(b) ? a : b, width_axis = bar_axis == a ? b : a;
    const double width = std::min(wide, extent(width_axis));
    const auto u = axis(bar_axis), way = cross(u, d);
    auto origin = with(with(middle, k, face + sign * moved), bar_axis, along(box->low, bar_axis));
    origin = with(origin, width_axis, start_of(way, width_axis, along(middle, width_axis) - width / 2, width));
    std::vector<std::string> sides;
    for (int i = 0; i < 4 * bars + 4; ++i)
        sides.push_back("side" + std::to_string(i));
    const auto bent = slab(zigzag(bars, thick, extent(bar_axis), room - moved), origin, u, d, width, step.id, "spring", sides);
    if (!bent)
        return bent.failure();
    Solid there = *moving;
    if (compressed) {
        const auto shifted = kernel::placed(moving->shape, kernel::shifted(times(d, travel)));
        if (!shifted)
            return shifted.failure();
        there = Solid{shifted->shape, naming::follow(shifted->faces, {&moving->faces}), moving->tolerance};
    }
    return one_body(joined(*in.body, *bent), there, "The spring does not join the two bodies.");
}

void read_spring(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view) {
    take_two(step, feature.params, "fixed", "moving", plan);
    const auto *direction = text_of(feature.params, "direction");
    step.references["direction"] = direction ? *direction : "-z";
    const auto *shown = text_of(feature.params, "shown");
    step.references["shown"] = shown ? *shown : "released";
    from_printer(step, model, "nozzle", "nozzle", 0.4);
    from_printer(step, model, "clearance", "hinge", 0.4); // R-FEAT-032 C3: the printer's print-in-place gap
    if (!step.values.contains("thickness"))
        step.values["thickness"] = 2 * step.values["nozzle"]; // R-FEAT-032: an assumed default
    if (!step.values.contains("width"))
        step.values["width"] = 10;
}

} // namespace eval::model_flex
