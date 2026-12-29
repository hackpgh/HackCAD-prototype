#include "core/drawing/dimension_views.h"

#include "core/drawing/change_sheet.h"
#include "core/drawing/dimension_layout.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/face_lines.h"
#include "core/drawing/import.h"
#include "core/drawing/sections.h"
#include "core/marks/face_marks.h"
#include "core/session.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using State = Found::State;
using Stop = std::function<bool()>;

json::Value stopped() { return {json::Object{{"stopped", {true}}}}; }
json::Value problem(const std::string &message) { return {json::Object{{"message", text(message)}}}; }

/** How a view puts points on paper, as `dimension_at` takes it back. */
json::Value place_json(const OnPaper &paper) {
    return {json::Object{{"x", number(paper.x)},
                         {"y", number(paper.y)},
                         {"scale", number(paper.scale)},
                         {"middleX", number(paper.middle.x)},
                         {"middleY", number(paper.middle.y)}}};
}

OnPaper place_of(const json::Value &value) {
    const auto at = [&](const char *name) { return number_in(value, name).value_or(0); };
    return {.x = at("x"), .y = at("y"), .scale = at("scale"), .middle = {at("middleX"), at("middleY")}};
}

const char *form_text(const Measured &measured) {
    switch (measured.form) {
    case Measured::Form::diameter:
        return "diameter";
    case Measured::Form::radius:
        return "radius";
    case Measured::Form::angle:
        return "angle";
    case Measured::Form::straight:
        break;
    }
    return "straight";
}

/** Reads the sheet that `args.sheet` names with its bodies, and gives that to `read`. */
template <typename Read> json::Value with_bodies(const Model &model, const json::Value &args, const Stop &stop, Read read) {
    const auto *sheet = sheet_named(model, text_in(args, "sheet"));
    if (!sheet)
        return problem("There is no such sheet");
    const auto bodies = Evaluated::of(model, stop);
    return bodies ? read(*bodies, *sheet) : stopped();
}

/** A face that can be picked for a mark or a geometric tolerance, with what it is marked as already. */
json::Value face_json(const FaceAt &one, const OnPaper &paper, const std::vector<marks::MarkNow> &marks) {
    json::Object face{{"body", text(one.body)},
                      {"face", {static_cast<double>(one.face)}},
                      {"form", text(form_name(one.line.form))},
                      {"numbers", {numbers_json(numbers_on_paper(one.line, paper))}}};
    for (const auto &mark : marks)
        if (mark.stands() && mark.has(one.body, one.face)) {
            face.emplace("mark", text(mark.mark.id));
            face.emplace("finish", json::Value{mark.mark.finish});
            face.emplace("datum", text(mark.mark.datum));
            break;
        }
    return {std::move(face)};
}

json::Value read_sheet_edges(const Model &model, const json::Value &args, const Stop &stop) {
    return with_bodies(model, args, stop, [&](const Evaluated &bodies, const Sheet &sheet) -> json::Value {
        json::Array views;
        const auto marks = marks::marks_now(model, bodies.plan, bodies.bodies);
        for (const auto &view : sheet.views) {
            if (stop && stop())
                return stopped();
            const auto place = place_in(bodies, sheet, view.kind);
            if (!place || !place->outlook.flat() || !place->gathered.failed.empty())
                continue;
            const auto lines = lines_of(*place, view);
            if (!lines)
                continue;
            json::Array items;
            for (const auto &one : pickable(bodies, *place, **lines))
                if (const auto anchor = drawing::anchor_of(bodies, one))
                    items.push_back({json::Object{{"form", text(form_name(one.shape.form))},
                                                  {"numbers", {numbers_json(numbers_on_paper(one.shape, place->paper))}},
                                                  {"of", to_json(*anchor)}}});
            json::Array faces;
            for (const auto &one : faces_edge_on(bodies, {.kind = view.kind, .place = *place, .lines = *lines}))
                faces.push_back(face_json(one, place->paper, marks));
            views.push_back({json::Object{{"view", text(view.kind)}, {"items", {std::move(items)}}, {"faces", {std::move(faces)}}}});
        }
        return {json::Object{{"views", {std::move(views)}}}};
    });
}

json::Value read_dimension_of(const Model &model, const json::Value &args, const Stop &stop) {
    return with_bodies(model, args, stop, [&](const Evaluated &bodies, const Sheet &sheet) -> json::Value {
        std::vector<Anchor> of;
        for (const auto &one : *args.member("of")->as<json::Array>())
            of.push_back(anchor_of(one));
        const auto kind = text_in(args, "view");
        const auto found = measure(bodies, sheet, kind, of);
        const auto place = place_in(bodies, sheet, kind);
        if (found.state == State::lost || !place)
            return problem(found.message);
        return {json::Object{{"measured", to_json(found.measured)},
                             {"form", text(form_text(found.measured))},
                             {"text", text(label_text(turned(found.measured, 0), display_of(model)))},
                             {"place", place_json(place->paper)}}};
    });
}

json::Value read_dimension_at(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto display = display_of(*model);
    const auto measured = measured_of(*args.member("measured"));
    const auto paper = place_of(*args.member("place"));
    const auto &at = *args.member("at");
    const auto put = drawing::put(measured, {number_in(at, "x").value_or(0), number_in(at, "y").value_or(0)}, paper, display);
    const auto now = turned(measured, put.turn);
    return {to_json(drawn(now, put.label, paper, label_text(now, display)))};
}

json::Value read_import_plan(const Model &model, const json::Value &args, const Stop &stop) {
    return with_bodies(model, args, stop, [&](const Evaluated &bodies, const Sheet &sheet) -> json::Value {
        const auto import = import_of(bodies, sheet, stop);
        if (!import)
            return stopped();
        json::Array dimensions, unplaced;
        for (const auto &one : import->dimensions) {
            json::Array sources;
            for (const auto &source : one.sources)
                sources.push_back(to_json(source));
            dimensions.push_back({json::Object{{"view", text(one.view)},
                                               {"sources", {std::move(sources)}},
                                               {"turn", number(one.turn)},
                                               {"label", to_json(one.label)},
                                               {"last", to_json(one.last)}}});
        }
        for (const auto &one : import->unplaced)
            unplaced.push_back({json::Object{
                {"source", to_json(one.source)}, {"name", text(one.name)}, {"text", text(tolerance::on_one_line(one.text))}, {"reason", text(one.reason)}}});
        return {json::Object{{"dimensions", {std::move(dimensions)}}, {"unplaced", {std::move(unplaced)}}}};
    });
}

template <json::Value (*Read)(const Model &, const json::Value &, const Stop &)>
json::Value now(const Session &session, const json::Value &args) {
    return Read(*session.document().snapshot(), args, {});
}

} // namespace

std::optional<SheetDimensions> dimensions_json(const Evaluated &bodies, const Sheet &sheet, const json::Value &args, const Stop &stop) {
    SheetDimensions list;
    const bool exported = flag_in(args, "exported").value_or(false);
    for (const auto &dimension : sheet.dimensions) {
        if (stop && stop())
            return std::nullopt;
        const auto place = place_in(bodies, sheet, dimension.view);
        if (!place)
            continue; // the view says that its part is gone
        const auto found = find(bodies, sheet, dimension);
        if (exported && found.state != State::ok) {
            list.left_out.push_back(text(dimension.id));
            continue;
        }
        const auto measured = shown(dimension, found);
        auto one = to_json(drawn(measured, dimension.label, place->paper, label_text(measured, display_of(bodies.model))));
        one.emplace("id", text(dimension.id));
        one.emplace("view", text(dimension.view));
        one.emplace("form", text(form_text(measured)));
        one.emplace("state", text(name(found.state)));
        one.emplace("message", text(found.state == State::ok ? std::string() : found.message));
        one.emplace("reason", text(found.reason));
        one.emplace("measured", to_json(found.state == State::ok ? found.measured : dimension.last));
        one.emplace("place", place_json(place->paper));
        json::Array sources;
        for (const auto &source : dimension.sources)
            sources.push_back(to_json(source));
        one.emplace("sources", json::Value{std::move(sources)});
        json::Array of, gone;
        for (std::size_t i = 0; i < dimension.of.size(); ++i) {
            of.push_back(to_json(dimension.of[i]));
            if (found.state != State::ok && !stands(bodies, sheet, dimension.view, dimension.of[i]))
                gone.push_back({static_cast<double>(i)});
        }
        one.emplace("of", json::Value{std::move(of)});
        one.emplace("gone", json::Value{std::move(gone)});
        list.drawn.push_back({std::move(one)});
    }
    return list;
}

std::vector<NamedView> dimension_views() {
    return {{"sheet_edges", &now<&read_sheet_edges>, true},
            {"dimension_of", &now<&read_dimension_of>, true},
            {"dimension_at", &read_dimension_at},
            {"import_plan", &now<&read_import_plan>, true},
            {"geometric_tolerance", &now<&read_geometric_tolerance>, true}};
}

std::vector<ApartView> dimension_apart_views() {
    return {{"sheet_edges", &read_sheet_edges}, {"dimension_of", &read_dimension_of}, {"import_plan", &read_import_plan}, {"geometric_tolerance", &read_geometric_tolerance}};
}

} // namespace core::drawing
