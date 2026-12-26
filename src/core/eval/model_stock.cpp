#include "core/eval/model_stock.h"

#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/naming/names.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

namespace eval::model_stock {

using kernel::Error;
using kernel::Failure;

namespace {

constexpr double SAME = 0.001; // mm: a part as long as its stock

/** What people call a piece of a form of stock. */
std::string piece_of(const std::string &form) {
    if (form == "sheet" || form == "plate" || form == "bar")
        return form;
    return form == "board" || form == "rough" ? "board" : "stock";
}

/** Whether pieces of a form are sold by their width, so that a part has it without being asked (C2). */
bool gives_width(const std::string &form) { return form == "board" || form == "rough"; }

/** Why a part does not come out of a stock, naming the side that is too long; empty when it does. A size the stock does not have is no limit. */
std::string too_large(double along, double across, const core::Source &stock, const std::string &piece, core::Units units) {
    const auto size = [&](const char *name) {
        const auto found = stock.values.find(name);
        return found == stock.values.end() ? 0 : found->second;
    };
    const double length = size("length"), width = size("width");
    if (length > 0 && along > length + SAME)
        return "Longer than the " + piece + " (" + ::stock::length_text(length, units) + ")";
    if (width > 0 && across > width + SAME)
        return "Wider than the " + piece + " (" + ::stock::length_text(width, units) + ")";
    return {};
}

} // namespace

std::string grain_of(const core::Feature &feature, const core::Source *stock) {
    if (const auto *picked = model_steps::text_of(feature.params, "grain"))
        return *picked;
    return stock && ::stock::entry_of(*stock).grain ? "length" : "";
}

void read_stock_cut(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view part) {
    step.references["process"] = "cut"; // C3; R-FAB-001 asks the first step of a body
    const auto turned = feature.params.find("angle");
    const auto *angle = turned == feature.params.end() ? nullptr : turned->second.as<double>();
    step.values["angle"] = angle ? *angle : 0;
    const auto place = feature.params.find("at");
    const auto at = model_steps::numbers_of(place == feature.params.end() ? nullptr : &place->second, 2);
    if (at.empty() && place != feature.params.end())
        return model_steps::refuse(step, Error::bad_input, "A place on a sheet needs X and Y");
    step.values["x"] = at.empty() ? 0 : at[0];
    step.values["y"] = at.empty() ? 0 : at[1];

    const auto owner = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == part; });
    const auto *stock = owner == model.parts.end() ? nullptr : (*owner)->stock.get();
    if (!stock)
        return model_steps::refuse(step, Error::bad_input, NO_STOCK);
    const auto form = ::stock::entry_of(*stock).form;
    const auto piece = piece_of(form);
    const auto thickness = stock->values.find("thickness");
    if (thickness == stock->values.end() || !(thickness->second > 0))
        return model_steps::refuse(step, Error::bad_input, stock->name + " has no thickness");
    step.values["thickness"] = thickness->second;
    if (!step.values.contains("width") && !step.problem) {
        const auto width = stock->values.find("width");
        if (!gives_width(form) || width == stock->values.end() || !(width->second > 0))
            return model_steps::refuse(step, Error::bad_input, "A part from a " + piece + " needs a width");
        step.values["width"] = width->second;
    }
    if (step.problem || !step.values.contains("length"))
        return model_steps::refuse(step, Error::bad_input, "A part needs a length");
    const double length = step.values["length"], width = step.values["width"];
    const auto grain = grain_of(feature, stock);
    const auto lying = too_large(length, width, *stock, piece, model.units);
    const auto turned_over = too_large(width, length, *stock, piece, model.units);
    // Without a grain it may lie either way; then the way that is said is the one its longer side takes.
    const auto &reason = grain == "width" ? turned_over : grain == "length" || length >= width ? lying : turned_over;
    if (!reason.empty() && (!grain.empty() || (!lying.empty() && !turned_over.empty())))
        model_steps::refuse(step, Error::bad_input, reason);
}

kernel::Result<Solid> stock_cut(const Inputs &inputs) {
    using kernel::Line;
    const auto &step = inputs.step;
    const double length = model_steps::value(step, "length"), width = model_steps::value(step, "width");
    const double thickness = model_steps::value(step, "thickness");
    if (!(length > 0 && width > 0 && thickness > 0))
        return Failure{Error::bad_input, NO_STOCK};
    const double turn = model_steps::value(step, "angle") * std::numbers::pi / 180;
    const kernel::Outline outline{Line{{0, 0}, {length, 0}}, Line{{length, 0}, {length, width}}, Line{{length, width}, {0, width}},
                                  Line{{0, width}, {0, 0}}};
    const kernel::Plane plane{.origin = {model_steps::value(step, "x"), model_steps::value(step, "y"), 0},
                              .x_axis = {std::cos(turn), std::sin(turn), 0},
                              .normal = {0, 0, 1}};
    const auto made = features::evaluate({{outline, {}, plane}}, {thickness});
    if (!made)
        return made.failure();
    // Its caps are called after the whole outline and its sides after the pieces of it, as those of a block.
    static const std::vector<std::vector<std::string>> pieces{{"line-1", "line-2", "line-3", "line-4"}};
    return Solid{made->shape, features::names(*made, step.id, naming::region(pieces.front()), pieces)};
}

} // namespace eval::model_stock
