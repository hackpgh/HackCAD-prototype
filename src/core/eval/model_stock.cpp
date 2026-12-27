#include "core/eval/model_stock.h"

#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/json.h"
#include "core/naming/names.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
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
std::string longer_or_wider(double along, double across, const core::Source &stock, core::Units units) {
    const auto piece = piece_of(::stock::entry_of(stock).form);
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

/** The direction of an axis by its letter. */
kernel::Vec3 axis(const std::string &letter) {
    return {letter == "x" ? 1.0 : 0.0, letter == "y" ? 1.0 : 0.0, letter == "z" ? 1.0 : 0.0};
}

/** The stock of a part; null when it has none. */
const core::Source *stock_of(const core::Model &model, std::string_view part) {
    const auto owner = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == part; });
    return owner == model.parts.end() ? nullptr : (*owner)->stock.get();
}

/** Takes the corner of `at` from the settings; false, and a problem, when it is not a place. */
bool take_place(Step &step, const core::Feature &feature) {
    const auto place = feature.params.find("at");
    const auto at = model_steps::numbers_of(place == feature.params.end() ? nullptr : &place->second, 2);
    if (at.empty() && place != feature.params.end()) {
        model_steps::refuse(step, Error::bad_input, "A place on a sheet needs X and Y");
        return false;
    }
    step.values["x"] = at.empty() ? 0 : at[0];
    step.values["y"] = at.empty() ? 0 : at[1];
    return true;
}

} // namespace

bool is_cut(std::string_view type) {
    return type == "stock_cut" || type == "cabinet" || type == "panel" || type == "drawers" || type == "glue_up";
}

kernel::Vec3 point_in(const Lying &lying, double along, double across, double up) {
    const auto on = [&](double kernel::Vec3::*axis) {
        return lying.corner.*axis + lying.along.*axis * along + lying.across.*axis * across + lying.up.*axis * up;
    };
    return {on(&kernel::Vec3::x), on(&kernel::Vec3::y), on(&kernel::Vec3::z)};
}

Lying lying(const Step &step) {
    const kernel::Vec3 corner{model_steps::value(step, "x"), model_steps::value(step, "y"), model_steps::value(step, "z")};
    const auto along = model_steps::reference(step, "along"), up = model_steps::reference(step, "up");
    if (!along.empty()) {
        const auto a = axis(along), t = axis(up);
        return {corner, a, {1 - a.x - t.x, 1 - a.y - t.y, 1 - a.z - t.z}, t};
    }
    const double turn = model_steps::value(step, "angle") * std::numbers::pi / 180;
    return {corner, {std::cos(turn), std::sin(turn), 0}, {-std::sin(turn), std::cos(turn), 0}, {0, 0, 1}};
}

const core::Source *take_stock(Step &step, const core::Model &model, std::string_view part, const char *none) {
    const auto *stock = stock_of(model, part);
    if (!stock) {
        model_steps::refuse(step, Error::bad_input, none);
        return nullptr;
    }
    const auto thickness = stock->values.find("thickness");
    if (thickness == stock->values.end() || !(thickness->second > 0)) {
        model_steps::refuse(step, Error::bad_input, stock->name + " has no thickness");
        return nullptr;
    }
    step.values["thickness"] = thickness->second;
    return stock;
}

std::string too_large(double length, double width, const core::Source &stock, core::Units units) {
    auto reason = longer_or_wider(length, width, stock, units);
    // Without a grain it may lie either way.
    return ::stock::entry_of(stock).grain || !longer_or_wider(width, length, stock, units).empty() ? reason : std::string();
}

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
    if (!take_place(step, feature))
        return;
    const auto *stock = take_stock(step, model, part, NO_STOCK);
    if (!stock)
        return;
    const auto form = ::stock::entry_of(*stock).form;
    if (!step.values.contains("width") && !step.problem) {
        const auto width = stock->values.find("width");
        if (!gives_width(form) || width == stock->values.end() || !(width->second > 0))
            return model_steps::refuse(step, Error::bad_input, "A part from a " + piece_of(form) + " needs a width");
        step.values["width"] = width->second;
    }
    if (step.problem || !step.values.contains("length"))
        return model_steps::refuse(step, Error::bad_input, "A part needs a length");
    const double length = step.values["length"], width = step.values["width"];
    const auto grain = grain_of(feature, stock);
    const auto lying = longer_or_wider(length, width, *stock, model.units);
    const auto turned_over = longer_or_wider(width, length, *stock, model.units);
    // Without a grain it may lie either way; then the way that is said is the one its longer side takes.
    const auto &reason = grain == "width" ? turned_over : grain == "length" || length >= width ? lying : turned_over;
    if (!reason.empty() && (!grain.empty() || (!lying.empty() && !turned_over.empty())))
        model_steps::refuse(step, Error::bad_input, reason);
}

std::vector<double> equal_boards(double width, double board) {
    // A width that is a whole number of boards but for rounding does not need one more.
    const double count = board > 0 ? std::ceil(width / board - 1e-6) : 1;
    return std::vector<double>(static_cast<std::size_t>(std::clamp(count, 1.0, 1000.0)), width / std::clamp(count, 1.0, 1000.0));
}

std::vector<double> boards_of(const Step &step) {
    auto widths = equal_boards(model_steps::value(step, "width"), model_steps::value(step, "board"));
    const auto kept = json::parse(model_steps::reference(step, "moved"));
    const auto moved = model_steps::numbers_of(kept ? &*kept : nullptr, widths.size() - 1);
    for (std::size_t i = 0; i < moved.size(); ++i) { // each joint takes from the one side what it gives the other
        widths[i] += moved[i];
        widths[i + 1] -= moved[i];
    }
    return widths;
}

void read_glue_up(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view part) {
    step.references["process"] = "cut";
    step.references["along"] = "x";
    step.references["up"] = "z";
    if (!take_place(step, feature))
        return;
    const auto *stock = take_stock(step, model, part, NO_LUMBER);
    if (!stock || step.problem)
        return;
    if (!gives_width(::stock::entry_of(*stock).form))
        return model_steps::refuse(step, Error::bad_input, NO_LUMBER);
    const auto size = [&](const char *name) {
        const auto found = stock->values.find(name);
        return found == stock->values.end() ? 0 : found->second;
    };
    step.values.try_emplace("board", size("width"));
    const double length = model_steps::value(step, "length"), width = model_steps::value(step, "width"), board = step.values["board"];
    if (!(length > 0 && width > 0))
        return model_steps::refuse(step, Error::bad_input, "A panel needs a length and a width");
    if (!(board >= LEAST_BOARD - SAME))
        return model_steps::refuse(step, Error::bad_input, "The boards must be at least " + ::stock::length_text(LEAST_BOARD, model.units) + " wide");
    // A dressed board is as wide as it is; rough ones come in random widths, and the one of the stock is only a start (R-WOOD-001 C4).
    const double widest = ::stock::entry_of(*stock).form == "board" ? size("width") : 0;
    if (widest > 0 && board > widest + SAME)
        return model_steps::refuse(step, Error::bad_input, "Wider than the board (" + ::stock::length_text(widest, model.units) + ")");
    if (auto reason = longer_or_wider(length, 0, *stock, model.units); !reason.empty()) // its width is what the glue is for (R-WOOD-003 C4)
        return model_steps::refuse(step, Error::bad_input, reason);
    // Moved joints belong to the number of boards that they were moved in.
    if (const auto moved = feature.params.find("moved"); moved != feature.params.end())
        if (const auto *list = moved->second.as<json::Array>(); list && list->size() + 1 == equal_boards(width, board).size())
            step.references["moved"] = json::write(moved->second);
    const auto widths = boards_of(step);
    if (widths.size() > 1 && *std::ranges::min_element(widths) < LEAST_BOARD - SAME)
        return model_steps::refuse(step, Error::bad_input,
                                   "Each board must stay at least " + ::stock::length_text(LEAST_BOARD, model.units) + " wide");
    if (widest > 0 && *std::ranges::max_element(widths) > widest + SAME)
        return model_steps::refuse(step, Error::bad_input, "A board would be wider than the stock (" + ::stock::length_text(widest, model.units) + ")");
}

kernel::Result<Solid> stock_cut(const Inputs &inputs) {
    using kernel::Line;
    const auto &step = inputs.step;
    const double length = model_steps::value(step, "length"), width = model_steps::value(step, "width");
    const double thickness = model_steps::value(step, "thickness");
    if (!(length > 0 && width > 0 && thickness > 0))
        return Failure{Error::bad_input, NO_STOCK};
    const auto [corner, along, across, up] = lying(step);
    // A plane has its Y a quarter turn after its X about its normal: from the other face when that is not the way across.
    const bool other_way = model_steps::dot({up.y * along.z - up.z * along.y, up.z * along.x - up.x * along.z, up.x * along.y - up.y * along.x}, across) < 0;
    const kernel::Outline outline{Line{{0, 0}, {length, 0}}, Line{{length, 0}, {length, width}}, Line{{length, width}, {0, width}},
                                  Line{{0, width}, {0, 0}}};
    const kernel::Plane plane{.origin = other_way ? model_steps::plus(corner, model_steps::times(up, thickness)) : corner,
                              .x_axis = along,
                              .normal = other_way ? model_steps::times(up, -1) : up};
    const auto made = features::evaluate({{outline, {}, plane}}, {thickness});
    if (!made)
        return made.failure();
    // Its caps are called after the whole outline and its sides after the pieces of it, as those of a block.
    static const std::vector<std::vector<std::string>> pieces{{"line-1", "line-2", "line-3", "line-4"}};
    return Solid{made->shape, features::names(*made, step.id, naming::region(pieces.front()), pieces)};
}

} // namespace eval::model_stock
