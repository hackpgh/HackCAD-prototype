/**
 * @file
 * The commands for the dimensions of a sheet (R-DRW-004, R-DRW-005): `add_dimension` for what was picked, `add_dimensions` for
 * those that the view `import_plan` placed, in one step of undo, `move_dimension`, `repair_dimension` and `remove_dimension`;
 * and `remove_view`, which takes the dimensions the hole table and the geometric tolerances of the view with it, and the sections and details taken from it with theirs.
 */
#include "core/drawing/change_sheet.h"
#include "core/drawing/dimension_layout.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/sections.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using State = Found::State;

constexpr const char *REPAIR = " · Pick another edge or Remove";

std::vector<Anchor> anchors_in(const json::Value &args) {
    std::vector<Anchor> anchors;
    if (const auto *list = args.member("of"); list && list->as<json::Array>())
        for (const auto &one : *list->as<json::Array>())
            anchors.push_back(anchor_of(one));
    return anchors;
}

/** Puts the label of a dimension at a place on paper. */
void put_at(SheetDimension &dimension, const Measured &measured, const kernel::Point2 &at, const Evaluated &bodies, const Sheet &sheet) {
    const auto place = place_in(bodies, sheet, dimension.view);
    if (!place)
        return;
    const auto put = drawing::put(measured, at, place->paper, display_of(bodies.model));
    dimension.label = put.label;
    dimension.turn = put.turn;
}

Outcome add_dimension(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &result) -> std::optional<Refusal> {
        SheetDimension dimension;
        dimension.view = text_in(args, "view");
        if (!view_of(sheet, dimension.view))
            return no_view(dimension.view);
        const auto bodies = Evaluated::of(before, {});
        const auto found = measure(*bodies, sheet, dimension.view, anchors_in(args));
        if (found.state != State::ok)
            return Refusal{found.message};
        dimension.of = found.of;
        dimension.last = found.measured;
        put_at(dimension, found.measured, point_in(args, "at").value_or(kernel::Point2{}), *bodies, sheet);
        dimension.id = "dimension-" + project_commands::next_number(result.model, "dimension");
        sheet.dimensions.push_back(std::move(dimension));
        return std::nullopt;
    });
}

Outcome add_dimensions(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &result) -> std::optional<Refusal> {
        for (const auto &one : *args.member("dimensions")->as<json::Array>()) {
            SheetDimension dimension{.id = {}, .view = text_in(one, "view"), .of = {}, .sources = {}, .turn = 0, .label = {}, .last = {}};
            if (!view_of(sheet, dimension.view) || dimension.view == "iso")
                return no_view(dimension.view);
            for (const auto &source : *one.member("sources")->as<json::Array>()) {
                dimension.sources.push_back(source_of(source));
                if (!attach::part_of(before, dimension.sources.back().feature))
                    return project_commands::unknown("feature", dimension.sources.back().feature);
            }
            dimension.turn = static_cast<int>(number_in(one, "turn").value_or(0));
            dimension.label = label_of(*one.member("label"));
            dimension.last = measured_of(*one.member("last"));
            dimension.id = "dimension-" + project_commands::next_number(result.model, "dimension");
            sheet.dimensions.push_back(std::move(dimension));
        }
        return std::nullopt;
    });
}

/** Changes the dimension that `args.dimension` names. */
template <typename Change> Outcome with_dimension(const Model &before, const json::Value &args, Change change) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto id = text_in(args, "dimension");
        const auto found = std::find_if(sheet.dimensions.begin(), sheet.dimensions.end(), [&](const auto &one) { return one.id == id; });
        if (found == sheet.dimensions.end())
            return project_commands::unknown("dimension", id);
        return change(sheet, found);
    });
}

using Spot = std::vector<SheetDimension>::iterator;

Outcome move_dimension(const Model &before, const json::Value &args) {
    return with_dimension(before, args, [&](Sheet &sheet, Spot place) -> std::optional<Refusal> {
        const auto bodies = Evaluated::of(before, {});
        const auto found = find(*bodies, sheet, *place);
        put_at(*place, found.state == State::ok ? found.measured : place->last, *point_in(args, "at"), *bodies, sheet);
        return std::nullopt;
    });
}

/** Gives a dimension other edges, or without `args.of` those that are like its own, which are then its own. */
Outcome repair_dimension(const Model &before, const json::Value &args) {
    return with_dimension(before, args, [&](Sheet &sheet, Spot place) -> std::optional<Refusal> {
        const auto of = anchors_in(args);
        const auto bodies = Evaluated::of(before, {});
        const auto found = of.empty() ? find(*bodies, sheet, *place) : measure(*bodies, sheet, place->view, of);
        if (found.state == State::lost || (!of.empty() && found.state != State::ok))
            return Refusal{of.empty() ? found.message + REPAIR : found.message};
        // Another sort of size has its label elsewhere: beside what is measured until it is dragged.
        if (found.measured.form != place->last.form)
            place->label = found.measured.form == Measured::Form::angle ? Label{.along = 0.5, .across = 20} : Label{.along = 0, .across = 10};
        if (found.measured.form != place->last.form || !found.measured.points)
            place->turn = found.measured.form == Measured::Form::angle && place->last.form == found.measured.form ? place->turn : 0;
        place->of = found.of;
        if (!of.empty())
            place->sources.clear();
        const auto own = place->last.form == found.measured.form ? place->last.tolerance : std::nullopt;
        place->last = found.measured;
        if (place->sources.empty())
            place->last.tolerance = own;
        return std::nullopt;
    });
}

Outcome remove_dimension(const Model &before, const json::Value &args) {
    return with_dimension(before, args, [&](Sheet &sheet, Spot place) -> std::optional<Refusal> {
        sheet.dimensions.erase(place);
        return std::nullopt;
    });
}

Outcome remove_view(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto kind = text_in(args, "view");
        if (!view_of(sheet, kind))
            return no_view(kind);
        std::vector<std::string> gone{kind}; // with the sections and details taken from it, and from those
        for (std::size_t i = 0; i < gone.size(); ++i)
            for (const auto &view : sheet.views)
                if (view.taken && view.taken->of == gone[i] && std::find(gone.begin(), gone.end(), view.kind) == gone.end())
                    gone.push_back(view.kind);
        const auto goes = [&](const std::string &one) { return std::find(gone.begin(), gone.end(), one) != gone.end(); };
        std::erase_if(sheet.views, [&](const auto &view) { return goes(view.kind); });
        std::erase_if(sheet.dimensions, [&](const auto &dimension) { return goes(dimension.view); });
        std::erase_if(sheet.hole_tables, [&](const auto &table) { return goes(table.view); });
        std::erase_if(sheet.frames, [&](const auto &frame) { return goes(frame.view); });
        if (sheet.views.empty())
            return Refusal{"A sheet keeps at least one view · Delete the sheet instead"};
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> dimension_commands() {
    return {{"add_dimension", &add_dimension, &always_needs_bodies},
            {"add_dimensions", &add_dimensions},
            {"move_dimension", &move_dimension, &always_needs_bodies},
            {"repair_dimension", &repair_dimension, &always_needs_bodies},
            {"remove_dimension", &remove_dimension},
            {"remove_view", &remove_view}};
}

} // namespace core::drawing
