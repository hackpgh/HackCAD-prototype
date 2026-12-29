/**
 * @file
 * The view `geometric_tolerance`: what the panel for geometric tolerances needs to know of a face (R-DRW-011, SCR-DRAW-01 E8).
 */
#include "core/drawing/change_sheet.h"
#include "core/drawing/dimension_views.h"
#include "core/drawing/face_symbols.h"
#include "core/drawing/geometric_tolerance.h"
#include "core/marks/face_marks.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace core::drawing {
namespace {

json::Value problem(const std::string &message) { return {json::Object{{"message", text(message)}}}; }

/** Where a face is, as commands take it. */
json::Value place_of(const marks::MarkNow &now) {
    return {json::Object{{"body", text(now.body)}, {"face", {static_cast<double>(now.numbers.front())}}}};
}

/** The datums of a part, each with its face when that is there. */
json::Array datums_json(const Evaluated &bodies, const std::string &part) {
    json::Array all;
    for (const auto &one : marks::marks_now(bodies.model, bodies.plan, bodies.bodies)) {
        if (one.mark.datum.empty() || marks::part_of(bodies.model, one.mark.face) != part)
            continue;
        json::Object datum{{"mark", text(one.mark.id)}, {"letter", text(one.mark.datum)}, {"name", text(marks::face_words(bodies.model, one.mark.face))}};
        if (one.stands())
            datum.emplace("face", place_of(one));
        all.push_back({std::move(datum)});
    }
    std::sort(all.begin(), all.end(), [](const auto &a, const auto &b) { return text_in(a, "letter") < text_in(b, "letter"); });
    return all;
}

} // namespace

json::Value read_geometric_tolerance(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    GeometricTolerance frame;
    if (const auto *picked = args.member("face")) {
        auto clicked = attach::clicked_face(model, text_in(*picked, "body"), number_in(*picked, "face").value_or(0));
        if (const auto *why = std::get_if<std::string>(&clicked))
            return problem(*why);
        frame.face = std::move(std::get<attach::ClickedFace>(clicked).name);
    } else {
        const auto *sheet = sheet_named(model, text_in(args, "sheet"));
        const auto id = text_in(args, "tolerance");
        const auto found = sheet ? std::find_if(sheet->frames.begin(), sheet->frames.end(), [&](const auto &one) { return one.id == id; }) : decltype(sheet->frames.begin()){};
        if (!sheet || found == sheet->frames.end())
            return problem("There is no such tolerance");
        frame = *found;
    }
    const auto bodies = Evaluated::of(model, stop);
    if (!bodies)
        return {json::Object{{"stopped", {true}}}};
    const auto now = marks::face_now(bodies->plan, bodies->bodies, frame.face);
    const auto form = form_of(*bodies, now);
    json::Array all;
    for (const auto &one : characteristics())
        all.push_back({json::Object{{"id", text(one.id)},
                                    {"name", text(one.name)},
                                    {"meaning", text(one.meaning)},
                                    {"picture", picture_of(one.id)},
                                    {"datum", {one.datum}},
                                    {"message", text(form ? misfit(one.id, *form) : "The face this belongs to is gone")}}});
    json::Array letters;
    for (const auto &letter : frame.datums)
        letters.push_back(text(letter));
    json::Object result{{"name", text(marks::face_words(model, frame.face))},
                        {"characteristics", {std::move(all)}},
                        {"datums", {datums_json(*bodies, marks::part_of(model, frame.face))}},
                        {"chosen", {std::move(letters)}},
                        {"characteristic", text(frame.characteristic)},
                        {"value", {frame.value}}};
    if (form)
        result.emplace("face", place_of(now));
    if (!frame.id.empty()) {
        result.emplace("missing", text(datums_of(*bodies, now, frame.datums).missing));
        result.emplace("wrong", text(frame_now(*bodies, frame).message));
    }
    return {std::move(result)};
}

} // namespace core::drawing
