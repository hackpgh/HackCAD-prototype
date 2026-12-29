/**
 * @file
 * The commands for geometric tolerances (R-DRW-011): `add_geometric_tolerance`, `set_geometric_tolerance`, `move_geometric_tolerance`
 * and `remove_geometric_tolerance`.
 */
#include "core/attach/body.h"
#include "core/drawing/change_sheet.h"
#include "core/drawing/face_symbols.h"
#include "core/drawing/geometric_tolerance.h"
#include "core/drawing/hole_tables.h"
#include "core/drawing/page.h"
#include "core/marks/face_marks.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::drawing {
namespace {

/** The value in mm: as given, or worked out once from what a member typed, as a length of the part. */
std::variant<double, std::string> value_of(const json::Value &value, const Evaluated &bodies, const GeometricTolerance &frame) {
    if (const auto *number = value.as<double>())
        return *number;
    const std::string typed = params::typed_in(bodies.model) == Units::mm ? "mm" : "in";
    const json::Value formula{json::Object{{"formula", value}, {"typed", {typed}}}};
    const auto result = params::field_value(params::Names(bodies.model), marks::part_of(bodies.model, frame.face), formula, params::Kind::length);
    if (const auto *problem = std::get_if<params::Problem>(&result))
        return problem->reason;
    return std::get<params::Quantity>(result).value;
}

/** Takes the characteristic, the value and the datums that some arguments give, and says why they cannot be. */
std::optional<Refusal> change(GeometricTolerance &frame, const json::Value &args, const Evaluated &bodies) {
    if (const auto characteristic = text_in(args, "characteristic"); !characteristic.empty())
        frame.characteristic = characteristic;
    if (const auto *given = args.member("value")) {
        auto value = value_of(*given, bodies, frame);
        if (auto *problem = std::get_if<std::string>(&value))
            return Refusal{std::move(*problem)};
        frame.value = std::get<double>(value);
    }
    if (const auto *datums = args.member("datums")) {
        frame.datums.clear();
        for (const auto &letter : *datums->as<json::Array>())
            frame.datums.push_back(*letter.as<std::string>());
    }
    if (frame.value <= 0)
        return Refusal{"The value must be more than 0"};
    const auto now = marks::face_now(bodies.plan, bodies.bodies, frame.face);
    const auto form = form_of(bodies, now);
    if (!form)
        return Refusal{"The face this belongs to is gone \u00B7 Pick another face or Remove"};
    if (auto problem = misfit(frame.characteristic, *form); !problem.empty())
        return Refusal{std::move(problem)};
    const auto datums = datums_of(bodies, now, frame.datums);
    if (!datums.missing.empty())
        return Refusal{"No face of this part is datum " + datums.missing + " \u00B7 Pick a datum face first"};
    if (datums.own)
        return Refusal{"This face is the datum itself \u00B7 Pick another datum"};
    if (auto problem = misfit(frame.characteristic, *form, frame.datums, datums.forms); !problem.empty())
        return Refusal{std::move(problem)};
    marks::note(frame.face, now, bodies.bodies);
    return std::nullopt;
}

/** Takes another face, when the arguments name one. */
std::optional<Refusal> take_face(GeometricTolerance &frame, const json::Value &args, const Model &model) {
    const auto *picked = args.member("face");
    if (!picked)
        return std::nullopt;
    auto clicked = attach::clicked_face(model, text_in(*picked, "body"), number_in(*picked, "face").value_or(0));
    if (auto *problem = std::get_if<std::string>(&clicked))
        return Refusal{std::move(*problem)};
    frame.face = std::move(std::get<attach::ClickedFace>(clicked).name);
    return std::nullopt;
}

/** Puts a frame at the place asked for, else where there is room. */
std::optional<Refusal> place_it(GeometricTolerance &frame, const json::Value &args, const Sheet &sheet, const Evaluated &bodies) {
    auto page = page_of(bodies, sheet, {});
    if (!page)
        return std::nullopt;
    lay_out(bodies, sheet, *page);
    symbols_on(bodies, sheet, *page, false);
    if (!find_place(frame, bodies, *page))
        return Refusal{frame.view.empty() ? "No view of this sheet shows this face from the side \u00B7 Add one that does"
                                          : "This view does not show the face from the side \u00B7 Pick it in a view where it is a line or a circle"};
    if (const auto at = point_in(args, "at")) {
        frame.x = at->x;
        frame.y = at->y;
    }
    return std::nullopt;
}

template <typename Change> Outcome with_frame(const Model &before, const json::Value &args, Change change) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto id = text_in(args, "tolerance");
        const auto frame = std::find_if(sheet.frames.begin(), sheet.frames.end(), [&](const auto &one) { return one.id == id; });
        if (frame == sheet.frames.end())
            return project_commands::unknown("tolerance", id);
        return change(sheet, frame);
    });
}

Outcome add_geometric_tolerance(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &result) -> std::optional<Refusal> {
        GeometricTolerance frame;
        frame.view = text_in(args, "view");
        if (!frame.view.empty() && !view_of(sheet, frame.view))
            return no_view(frame.view);
        if (auto refused = take_face(frame, args, before))
            return refused;
        const auto part = marks::part_of(before, frame.face);
        if (std::find(sheet.parts.begin(), sheet.parts.end(), part) == sheet.parts.end())
            return Refusal{"This face belongs to a part that is not on this sheet"};
        const auto bodies = Evaluated::of(before, {});
        if (auto refused = change(frame, args, *bodies))
            return refused;
        if (auto refused = place_it(frame, args, sheet, *bodies))
            return refused;
        frame.id = "geometric-tolerance-" + project_commands::next_number(result.model, "geometric-tolerance");
        sheet.frames.push_back(std::move(frame));
        return std::nullopt;
    });
}

Outcome set_geometric_tolerance(const Model &before, const json::Value &args) {
    return with_frame(before, args, [&](Sheet &, auto frame) -> std::optional<Refusal> {
        if (auto refused = take_face(*frame, args, before))
            return refused;
        return change(*frame, args, *Evaluated::of(before, {}));
    });
}

Outcome move_geometric_tolerance(const Model &before, const json::Value &args) {
    return with_frame(before, args, [&](Sheet &, auto frame) -> std::optional<Refusal> {
        const auto at = *point_in(args, "at");
        frame->x = at.x;
        frame->y = at.y;
        return std::nullopt;
    });
}

Outcome remove_geometric_tolerance(const Model &before, const json::Value &args) {
    return with_frame(before, args, [&](Sheet &sheet, auto frame) -> std::optional<Refusal> {
        sheet.frames.erase(frame);
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> geometric_tolerance_commands() {
    return {{"add_geometric_tolerance", &add_geometric_tolerance, &always_needs_bodies},
            {"set_geometric_tolerance", &set_geometric_tolerance, &always_needs_bodies},
            {"move_geometric_tolerance", &move_geometric_tolerance},
            {"remove_geometric_tolerance", &remove_geometric_tolerance}};
}

} // namespace core::drawing
