#include "core/eval/model_turning.h"

#include "core/attach/attachment.h"
#include "core/eval/model_shapes.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/features/extrude.h"
#include "core/json.h"
#include "core/naming/names.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"
#include "core/turning/profile.h"

#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_turning {

using kernel::Error;
using kernel::Vec3;
using model_steps::dot;
using model_steps::times;

namespace {

constexpr double SQUARE = 0.001; // mm that the sides of a square blank may differ

/** The part of the blank that stays square: more than all of it above the station, so that no face lies on one of the blank. */
kernel::Result<features::Named> square_part(const Step &step, const kernel::Plane &plane, double side, double station) {
    using kernel::Line;
    const kernel::Outline outline{Line{{-side, -station}, {side, -station}}, Line{{side, -station}, {side, side}}, Line{{side, side}, {-side, side}},
                                  Line{{-side, side}, {-side, -station}}};
    const auto made = features::evaluate({{outline, {}, model_steps::moved_by(plane, -side)}}, {2 * side});
    if (!made)
        return made.failure();
    static const std::vector<std::vector<std::string>> pieces{{"square-1", "square-2", "square-3", "square-4"}};
    return features::Named{made->shape, features::names(*made, step.id, naming::region(pieces.front()), pieces)};
}

} // namespace

// trace: R-WOOD-013.C1
std::variant<Blank, std::string> blank_of(const Plan &plan, std::string_view id, std::string_view facing) {
    const auto *body = body_in(plan, id);
    if (!body || body->steps.empty())
        return "There is no blank " + std::string(id) + ".";
    const auto &step = body->steps.front();
    if (!model_stock::is_cut(step.type))
        return std::string("Cut the blank from a stock first: a turned part starts as a square part from a stock.");
    if (step.problem)
        return step.problem->reason;
    const double length = model_steps::value(step, "length"), width = model_steps::value(step, "width"),
                 thickness = model_steps::value(step, "thickness");
    if (!(length > 0 && width > 0) || std::abs(width - thickness) > SQUARE)
        return std::string("The blank must be square: its width and thickness must be the same.");
    const auto lying = model_stock::lying(step);
    const bool stands = lying.along.z > 0.5; // its length starts at the floor
    const auto normal = facing == "down"    ? times(lying.up, -1)
                        : facing == "right" ? lying.across
                        : facing == "left"  ? times(lying.across, -1)
                                            : lying.up;
    const auto y = times(lying.along, stands ? 1 : -1);
    const Vec3 x{y.y * normal.z - y.z * normal.y, y.z * normal.x - y.x * normal.z, y.x * normal.y - y.y * normal.x};
    return Blank{{model_stock::point_in(lying, stands ? length : 0, width / 2, thickness / 2), x, normal}, width, length};
}

std::string facing_of(const Body &body, const Vec3 &normal) {
    const auto lying = model_stock::lying(body.steps.front());
    if (const double up = dot(normal, lying.up); std::abs(up) > 0.9)
        return up > 0 ? "up" : "down";
    if (const double across = dot(normal, lying.across); std::abs(across) > 0.9)
        return across > 0 ? "right" : "left";
    return "up";
}

// trace: R-WOOD-013.C4, C5
kernel::Result<Solid> turn(const Inputs &inputs) {
    const auto &step = inputs.step;
    auto profile = model_shapes::revolved(inputs);
    if (!profile)
        return profile.failure();
    std::optional<features::Named> tool = std::move(*profile);
    if (const double square = model_steps::value(step, "square"); square > 0) {
        const auto plane = model_steps::plane_of(inputs);
        if (!plane)
            return plane.failure();
        auto top = square_part(step, *plane, model_steps::value(step, "side"), square);
        if (!top)
            return top.failure();
        if (auto bad = model_steps::join_into(tool, std::move(*top)))
            return *bad;
    }
    return model_steps::combined(inputs, *tool);
}

void read_turning(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view /*part*/) {
    step.references["operation"] = "intersect";
    const auto drawing = model_steps::drawing_of(step, model, model_steps::text_of(feature.params, "sketch"));
    if (!drawing)
        return;
    const auto attachment = drawing->params.find("attachment");
    const auto *on = attachment == drawing->params.end() ? nullptr : attachment->second.member("blank");
    if (!on)
        return model_steps::refuse(step, Error::bad_input, drawing->name + " is no turning profile.");
    const auto &body = *on->as<std::string>();
    step.references["body"] = body;
    const auto blank = blank_of(plan, body, *attachment->second.member("facing")->as<std::string>());
    if (const auto *why = std::get_if<std::string>(&blank))
        return model_steps::refuse(step, Error::lost_reference, *why);
    const auto &[plane, side, length] = std::get<Blank>(blank);
    const auto read = sketch::from_json(drawing->params);
    if (const auto *why = std::get_if<std::string>(&read))
        return model_steps::refuse(step, Error::bad_input, *why);
    const auto &profile = std::get<sketch::Sketch>(read);
    const auto square = step.values.find("square");
    const auto wrong = turning::faults(profile, {side, length, model.units}, square == step.values.end() ? std::nullopt : std::optional(square->second));
    if (!wrong.empty())
        return model_steps::refuse(step, Error::bad_input, wrong.front().says);
    json::Array names;
    for (const auto &region : sketch::regions(profile).list)
        names.push_back({region.name});
    const auto regions = model_steps::regions_json(step, *drawing, names);
    if (step.problem)
        return;
    step.references["regions"] = json::write(regions);
    step.references["axis"] = json::write(model_steps::numbers({0, 0, 0, -length}));
    step.references["plane"] = json::write(core::attach::to_json(plane));
    step.values["side"] = side;
}

} // namespace eval::model_turning
