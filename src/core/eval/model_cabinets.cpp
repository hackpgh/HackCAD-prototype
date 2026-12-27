#include "core/eval/model_cabinets.h"

#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/features/extrude.h"
#include "core/json.h"
#include "core/kernel/motion.h"
#include "core/naming/names.h"

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_cabinets {

using features::cabinet::Board;
using kernel::Error;
using model_steps::reference;
using model_steps::value;

namespace {

constexpr const char *CABINET = "cabinet", *DRAWERS = "drawers";

/** A step by the feature that made it; null when it is not there. */
const Step *step_in(const Plan &plan, std::string_view id) {
    const auto *body = body_in(plan, id);
    return body && !body->steps.empty() ? &body->steps.front() : nullptr;
}

/** The thickness of every part that belongs to a step, from their stocks, as values `t.<role>`. */
void take_thicknesses(Step &step, const core::Model &model) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            const auto *of = feature->type == "panel" ? model_steps::text_of(feature->params, "of") : nullptr;
            const auto *role = of && *of == step.id ? model_steps::text_of(feature->params, "role") : nullptr;
            if (!role || !part->stock)
                continue;
            if (const auto thick = part->stock->values.find("thickness"); thick != part->stock->values.end())
                step.values["t." + *role] = thick->second;
        }
}

std::map<std::string, double, std::less<>> thicknesses(const Step &step) {
    std::map<std::string, double, std::less<>> all;
    for (const auto &[name, number] : step.values)
        if (name.starts_with("t."))
            all.emplace(name.substr(2), number);
    return all;
}

/** Puts a box into the step, as model_stock::stock_cut() reads it, and checks it with what its joints add against the stock. */
void take_board(Step &step, const Board &board, const core::Source &stock, const kernel::Vec3 &corner, core::Units units) {
    step.values["x"] = corner.x + board.low.x;
    step.values["y"] = corner.y + board.low.y;
    step.values["z"] = corner.z + board.low.z;
    step.values["length"] = board.length;
    step.values["width"] = board.width;
    step.references["along"] = std::string(1, board.along);
    step.references["up"] = std::string(1, board.up);
    if (auto reason = model_stock::too_large(board.length + board.longer, board.width + board.wider, stock, units); !reason.empty())
        model_steps::refuse(step, Error::bad_input, features::cabinet::called(reference(step, "role")) + ": " + reason);
}

/** Whether the step that another one belongs to can be used; when not, the other one says why. */
bool usable(Step &step, const Step *main) {
    if (!main || (main->type != CABINET && main->type != DRAWERS)) {
        model_steps::refuse(step, Error::lost_reference, "The part with the settings that this one belongs to is not there any more.");
        return false;
    }
    if (main->suppressed || !main->because.empty()) {
        step.because = main->because.empty() ? main->name : main->because;
        return false;
    }
    if (main->problem) { // said once, on the step with the settings
        step.because = main->name;
        return false;
    }
    return true;
}

/** The corner of the cabinet in the project. */
kernel::Vec3 corner_of(const Step &main) { return {value(main, "atX"), value(main, "atY"), 0}; }

} // namespace

void refuse(Step &step, const features::cabinet::Problem &problem) {
    if (step.problem)
        return;
    model_steps::refuse(step, Error::bad_input, problem.reason);
    step.references["field"] = problem.field;
    step.values["smallest"] = problem.smallest;
}

std::optional<features::cabinet::Cabinet> cabinet_in(const Plan &plan, std::string_view id) {
    const auto *main = step_in(plan, id);
    if (!main || main->type != CABINET)
        return std::nullopt;
    features::cabinet::Cabinet all{.width = value(*main, "outerWidth"), .depth = value(*main, "outerDepth"), .height = value(*main, "outerHeight"),
                                   .thickness = thicknesses(*main)};
    all.offset["left"] = value(*main, "offset");
    for (const auto &body : plan.bodies)
        if (const auto &step = body.steps.front(); step.type == "panel" && reference(step, "of") == id)
            all.offset[reference(step, "role")] = value(step, "offset");
    return all;
}

std::optional<features::cabinet::Drawers> drawers_in(const Plan &plan, std::string_view id) {
    const auto *main = step_in(plan, id);
    if (!main || main->type != DRAWERS)
        return std::nullopt;
    features::cabinet::Drawers all{.in = {.left = value(*main, "in.left"), .right = value(*main, "in.right"), .bottom = value(*main, "in.bottom"),
                                          .top = value(*main, "in.top"), .front = value(*main, "in.front"), .depth = value(*main, "in.depth")},
                                   .count = static_cast<int>(value(*main, "count")),
                                   .graduated = reference(*main, "heights") == "graduated",
                                   .inset = reference(*main, "fronts") == "inset",
                                   .slide = {.name = reference(*main, "slide"), .length = value(*main, "slide.length"), .gap = value(*main, "slide.gap"),
                                             .travel = value(*main, "slide.travel"), .height = value(*main, "slide.height")},
                                   .thickness = thicknesses(*main)};
    return all;
}

void read_cabinet(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view part) {
    step.references["process"] = "cut";
    step.references["role"] = "left";
    const auto place = feature.params.find("at");
    const auto at = model_steps::numbers_of(place == feature.params.end() ? nullptr : &place->second, 2);
    step.values["atX"] = at.empty() ? 0 : at[0];
    step.values["atY"] = at.empty() ? 0 : at[1];
    // `width` of a step is that of its own box.
    for (const auto &[size, outer] : {std::pair{"width", "outerWidth"}, std::pair{"depth", "outerDepth"}, std::pair{"height", "outerHeight"}})
        step.values[outer] = value(step, size);
    const auto *stock = model_stock::take_stock(step, model, part, model_stock::NO_SHEET);
    if (!stock || step.problem)
        return;
    take_thicknesses(step, model);
    step.values["t.left"] = step.values["thickness"];
    features::cabinet::Cabinet all{.width = value(step, "outerWidth"), .depth = value(step, "outerDepth"), .height = value(step, "outerHeight"),
                                   .thickness = thicknesses(step), .offset = {{"left", value(step, "offset")}}};
    if (const auto problem = features::cabinet::problem(all, model.units))
        return refuse(step, *problem);
    take_board(step, features::cabinet::board(all, "left"), *stock, corner_of(step), model.units);
}

void read_panel(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    step.references["process"] = "cut";
    const auto *of = model_steps::text_of(feature.params, "of"), *role = model_steps::text_of(feature.params, "role");
    step.references["of"] = of ? *of : "";
    step.references["role"] = role ? *role : "";
    const auto *main = step_in(plan, step.references["of"]);
    if (!usable(step, main))
        return;
    const auto *stock = model_stock::take_stock(step, model, part, model_stock::NO_SHEET);
    if (!stock || step.problem)
        return;
    if (main->type == DRAWERS) {
        const auto all = *drawers_in(plan, main->id);
        return take_board(step, features::cabinet::board(all, step.references["role"]), *stock, corner_of(*main), model.units);
    }
    auto all = *cabinet_in(plan, main->id);
    all.offset[step.references["role"]] = value(step, "offset");
    if (const auto problem = features::cabinet::problem(all, model.units))
        return refuse(step, *problem);
    take_board(step, features::cabinet::board(all, step.references["role"]), *stock, corner_of(*main), model.units);
}

void read_drawers(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    step.references["process"] = "cut";
    step.references["role"] = "1.front";
    const auto text = [&](const char *name) {
        const auto *found = model_steps::text_of(feature.params, name);
        return found ? *found : std::string();
    };
    step.references["cabinet"] = text("cabinet");
    step.references["heights"] = text("heights");
    step.references["fronts"] = text("fronts");
    const auto *main = step_in(plan, step.references["cabinet"]);
    if (main && main->type != CABINET)
        main = nullptr;
    if (!usable(step, main))
        return;
    step.values["atX"] = value(*main, "atX");
    step.values["atY"] = value(*main, "atY");
    const auto in = features::cabinet::opening(*cabinet_in(plan, main->id));
    for (const auto &[name, number] : {std::pair{"in.left", in.left}, std::pair{"in.right", in.right}, std::pair{"in.bottom", in.bottom},
                                       std::pair{"in.top", in.top}, std::pair{"in.front", in.front}, std::pair{"in.depth", in.depth}})
        step.values[name] = number;
    if (const auto slide = feature.params.find("slides"); slide != feature.params.end()) {
        for (const char *name : {"length", "gap", "travel", "height"})
            if (const auto *number = slide->second.member(name); number && number->as<double>())
                step.values[std::string("slide.") + name] = *number->as<double>();
        const auto *size = slide->second.member("size");
        step.references["slide"] = size && size->as<std::string>() ? *size->as<std::string>() : "";
    }
    const auto *stock = model_stock::take_stock(step, model, part, model_stock::NO_SHEET);
    if (!stock || step.problem)
        return;
    take_thicknesses(step, model);
    step.values["t.1.front"] = step.values["thickness"];
    Plan own;
    own_body(own, step, part);
    const auto all = *drawers_in(own, step.id);
    if (const auto problem = features::cabinet::problem(all, model.units))
        return refuse(step, *problem);
    take_board(step, features::cabinet::board(all, "1.front"), *stock, corner_of(step), model.units);
}

void read_slides(Step &step, const core::Feature &feature, const core::Model & /*model*/, const Plan &plan, std::string_view /*part*/) {
    step.references["bought"] = "yes";
    const auto *of = model_steps::text_of(feature.params, "of");
    step.references["of"] = of ? *of : "";
    const auto *main = step_in(plan, step.references["of"]);
    if (!usable(step, main))
        return;
    const auto all = drawers_in(plan, main->id);
    if (!all)
        return model_steps::refuse(step, Error::bad_input, "These slides belong to no drawers.");
    const auto corner = corner_of(*main);
    const auto both = features::cabinet::slides(*all, static_cast<int>(value(step, "drawer", 1)));
    step.values["x"] = corner.x + both[0].low.x;
    step.values["x2"] = corner.x + both[1].low.x;
    step.values["y"] = corner.y + both[0].low.y;
    step.values["z"] = both[0].low.z;
    step.values["length"] = both[0].length;
    step.values["width"] = both[0].width;
    step.values["thickness"] = both[0].thickness;
    step.references["along"] = "y";
    step.references["up"] = "x";
}

kernel::Result<Solid> slides(const Inputs &inputs) {
    std::vector<Solid> both;
    for (const char *x : {"x", "x2"}) {
        auto one = inputs.step;
        one.values["x"] = value(one, x);
        auto made = model_stock::stock_cut({.step = one, .body = nullptr, .others = {}});
        if (!made)
            return made.failure();
        both.push_back(Solid{.shape = made->shape, .faces = naming::copied(made->faces, one.id, both.empty() ? "left" : "right")});
    }
    const auto together = kernel::gathered({both[0].shape, both[1].shape});
    if (!together)
        return together.failure();
    return Solid{.shape = together->shape, .faces = naming::follow(together->faces, {&both[0].faces, &both[1].faces})};
}

} // namespace eval::model_cabinets
