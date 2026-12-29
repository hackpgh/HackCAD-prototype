/**
 * @file
 * The views of the module `drawing`: `sheet_plan`, where the views of a new sheet would go (R-DRW-001), `sheet`, a sheet with
 * the lines of its views on paper (R-DRW-002, R-DRW-003), and `sheets`, the list of them.
 */
#include "core/drawing/views.h"

#include "core/drawing/change_sheet.h"
#include "core/drawing/dimension_views.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/face_symbols.h"
#include "core/drawing/hidden_depth.h"
#include "core/drawing/hole_tables.h"
#include "core/drawing/layout.h"
#include "core/drawing/lines.h"
#include "core/drawing/section_views.h"
#include "core/drawing/sections.h"
#include "core/drawing/shown.h"
#include "core/drawing/threads.h"
#include "core/drawing/title_block.h"
#include "core/eval/evaluator.h"
#include "core/profiles.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

constexpr const char *NOTHING = "Nothing to draw yet · Make a part in Model first";
constexpr const char *DELETED = "The part was deleted";
/** How far inside the outline of a view a line has to be to count as a feature (mm of the part). */
constexpr double INSIDE = 0.01;

/** The parts that `args.parts` names; all parts of the model when it names none. */
std::vector<std::string> parts_of(const Model &model, const json::Value &args) {
    std::vector<std::string> parts;
    if (const auto *list = args.member("parts"); list && list->as<json::Array>())
        for (const auto &one : *list->as<json::Array>())
            if (const auto *id = one.as<std::string>())
                parts.push_back(*id);
    if (parts.empty())
        for (const auto &part : model.parts)
            parts.push_back(part->id);
    return parts;
}

/** How the template of the project type draws (`plain`, `shop` or `woodworking`). */
std::string layout_of_type(const Model &model) {
    const auto &profiles = builtin_profiles();
    const auto *type = find_type(profiles, model.type);
    if (!type)
        type = find_type(profiles, model.based_on);
    const std::string chosen = type ? type->drawing_template : std::string();
    if (chosen == "woodworking_plan")
        return "woodworking";
    if (chosen == "machining_drawing")
        return "shop";
    return "plain";
}

/** Whether a mark lies inside the outline of a view and does not touch it. */
bool well_inside(const Mark &mark, const std::pair<kernel::Point2, kernel::Point2> &box) {
    const auto &n = mark.shape.numbers;
    double x = 0, y = 0, reach = 0;
    if (mark.shape.form == kernel::Shadow::Form::line && n.size() == 4) {
        x = (n[0] + n[2]) / 2;
        y = (n[1] + n[3]) / 2;
    } else if ((mark.shape.form == kernel::Shadow::Form::circle || mark.shape.form == kernel::Shadow::Form::arc) && n.size() >= 3) {
        x = n[0];
        y = n[1];
        reach = n[2];
    } else {
        return false;
    }
    return x - reach > box.first.x + INSIDE && x + reach < box.second.x - INSIDE && y - reach > box.first.y + INSIDE &&
           y + reach < box.second.y - INSIDE;
}

/**
 * Whether a part is a plate with features on its bottom face (R-DRW-001 C3): thinner than a quarter of its width, and seen from
 * below with lines inside its outline.
 */
bool is_flat(const Gathered &gathered) {
    const double width = std::min(gathered.high.x - gathered.low.x, gathered.high.y - gathered.low.y);
    if (gathered.high.z - gathered.low.z >= width / 4)
        return false;
    const auto bottom =
        lines_of(gathered.shapes, {.bodies = gathered.keys, .kind = "bottom", .hidden = false, .smooth = false});
    if (!bottom)
        return false;
    const auto box = seen_box(*look_of("bottom"), gathered.low, gathered.high);
    return std::any_of((*bottom)->marks.begin(), (*bottom)->marks.end(),
                       [&](const Mark &mark) { return !mark.hidden && well_inside(mark, box); });
}

json::Value plan_json(const SheetWish &wish, const std::string &layout, const SheetPlan &plan) {
    json::Array views;
    for (const auto &view : plan.views)
        views.push_back({json::Object{{"kind", text(view.kind)},
                                      {"x", number(view.x)},
                                      {"y", number(view.y)},
                                      {"width", number(view.width)},
                                      {"height", number(view.height)}}});
    return {json::Object{{"size", text(wish.size)},
                         {"portrait", {wish.portrait}},
                         {"projection", text(wish.projection)},
                         {"layout", text(layout)},
                         {"paper", paper_json(plan.paper)},
                         {"fits", {plan.fits}},
                         {"flat", {wish.flat}},
                         {"scale", number(plan.scale)},
                         {"scaleText", text(plan.scale > 0 ? scale_text(plan.scale) : std::string())},
                         {"views", {std::move(views)}},
                         {"message", text(plan.message)},
                         {"next", text(plan.next)}}};
}

/** A view of a sheet with its lines on paper. */
json::Value view_json(const Evaluated &bodies, const Sheet &sheet, const SheetView &view) {
    const double scale = view.scale > 0 ? view.scale : sheet.scale;
    json::Object result{{"kind", text(view.kind)},     {"x", number(view.x)},          {"y", number(view.y)},
                        {"scale", number(scale)},      {"hidden", {view.hidden}},      {"smooth", {view.smooth}},
                        {"refs", {view.refs}},         {"free", {view.free}},          {"state", text("ok")},
                        {"message", text("")},         {"lines", {json::Array{}}},     {"centres", {json::Array{}}},
                        {"threads", {json::Array{}}}};
    if (const auto parent = parent_of(sheet, view.kind)) // which way a drag keeps it in line (R-DRW-002 C6)
        result["parent"] = json::Value{json::Object{{"kind", text(parent->kind)}, {"sharesX", {parent->shares_x}}}};
    if (view.scale > 0 && std::abs(view.scale - sheet.scale) > 1e-12)
        result["scaleText"] = text(scale_text(view.scale)); // beside a view whose scale differs (R-DRW-001 C5)
    if (view.taken) {
        result["title"] = text(title_of(sheet, view));
        result["of"] = text(view.taken->of);
    }
    const auto place = place_in(bodies, sheet, view.kind);
    const auto gathered = place ? place->gathered : gather(bodies.model, bodies.results, sheet.parts, view.refs);
    if (gathered.deleted || (gathered.shapes.empty() && gathered.failed.empty())) {
        result["state"] = text("deleted");
        result["message"] = text(DELETED);
        return {std::move(result)};
    }
    if (!gathered.failed.empty()) {
        result["state"] = text("failed");
        result["message"] = text("The part could not be rebuilt at " + gathered.failed + " · Showing its last lines");
    }
    if (!place)
        return {std::move(result)};
    const auto &paper = place->paper;
    const auto low = paper.at(place->box.first), high = paper.at(place->box.second);
    result["box"] = rect_json({.x = low.x, .y = low.y, .width = high.x - low.x, .height = high.y - low.y});
    if (!gathered.failed.empty())
        return {std::move(result)}; // the window keeps the lines it had (R-DRW-003 C6)
    const auto lines = lines_of(*place, view);
    if (!lines) {
        result["state"] = text("failed");
        result["message"] = text("The lines of this view could not be computed: " + lines.failure().reason);
        return {std::move(result)};
    }
    json::Array marks;
    for (const auto &mark : (*lines)->marks)
        marks.push_back({json::Object{{"style", text(mark.hidden ? "hidden" : "visible")},
                                      {"form", text(form_name(mark.shape.form))},
                                      {"numbers", {numbers_json(numbers_on_paper(mark.shape, paper))}}}});
    result["lines"] = json::Value{std::move(marks)};
    result["centres"] = json::Value{centres_json(**lines, paper, view.taken && view.taken->radius > 0 ? 0 : CENTRE_PAST)};
    result["threads"] = json::Value{threads_json(bodies, *place, view)};
    if (auto cuts = cuts_json(*place, **lines); !cuts.empty())
        result["cuts"] = json::Value{std::move(cuts)};
    if (auto cuttings = cuttings_json(bodies, sheet, view.kind, *place); !cuttings.empty())
        result["cuttings"] = json::Value{std::move(cuttings)};
    return {std::move(result)};
}

json::Value read_sheets(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    json::Array list;
    for (const auto &sheet : model->sheets) {
        json::Array parts;
        for (const auto &id : sheet->parts)
            parts.push_back(text(id));
        list.push_back({json::Object{{"id", text(sheet->id)},
                                     {"name", text(sheet->name)},
                                     {"size", text(sheet->size)},
                                     {"portrait", {sheet->portrait}},
                                     {"parts", {std::move(parts)}}}});
    }
    return {json::Object{{"sheets", {std::move(list)}}}};
}

json::Value read_sheet_plan_now(const Session &session, const json::Value &args) {
    return read_sheet_plan(*session.document().snapshot(), args, {});
}

json::Value read_sheet_now(const Session &session, const json::Value &args) {
    return read_sheet(*session.document().snapshot(), args, {});
}

} // namespace

json::Value read_sheet_plan(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const bool inches = model.units != Units::mm;
    SheetWish wish{.size = inches ? "Letter" : "A4",
                   .portrait = false,
                   .projection = inches ? "third" : "first", // R-DRW-001 C7
                   .flat = false,
                   .units = model.units};
    std::string layout = layout_of_type(model);
    json::Object defaults{{"size", text(wish.size)}, {"portrait", {false}}, {"projection", text(wish.projection)}, {"layout", text(layout)}};
    if (const auto *size = text_member(args, "size"))
        wish.size = *size;
    if (const auto *portrait = args.member("portrait"); portrait && portrait->as<bool>())
        wish.portrait = *portrait->as<bool>();
    if (const auto *projection = text_member(args, "projection"))
        wish.projection = *projection;
    if (const auto *chosen = text_member(args, "layout"))
        layout = *chosen;
    const auto results = evaluated(model, stop);
    if (!results)
        return {json::Object{{"stopped", {true}}}};
    const auto parts = parts_of(model, args);
    const auto gathered = gather(model, *results, parts, false);
    SheetPlan plan;
    if (gathered.shapes.empty()) {
        plan.paper = paper_of(wish.size, wish.portrait).value_or(kernel::Point2{});
        plan.message = NOTHING; // R-DRW-001 C8
    } else {
        wish.flat = layout == "woodworking" && is_flat(gathered);
        std::vector<ViewSize> sizes;
        for (const auto &kind : kinds_of(wish.flat)) {
            const auto box = seen_box(*look_of(kind), gathered.low, gathered.high);
            sizes.push_back({.kind = kind, .width = box.second.x - box.first.x, .height = box.second.y - box.first.y});
        }
        plan = plan_sheet(wish, sizes);
    }
    auto result = plan_json(wish, layout, plan);
    auto &object = std::get<json::Object>(result.content);
    object.emplace("empty", json::Value{gathered.shapes.empty()});
    object.emplace("defaults", json::Value{std::move(defaults)});
    json::Array ids;
    for (const auto &id : parts)
        if (has_part(model, id))
            ids.push_back(text(id));
    object.emplace("parts", json::Value{std::move(ids)});
    return result;
}

json::Value read_sheet(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto *id = text_member(args, "sheet");
    const auto *sheet = id ? sheet_named(model, *id) : nullptr;
    if (!sheet)
        return {json::Object{{"message", text("There is no such sheet")}}};
    const auto bodies = Evaluated::of(model, stop);
    if (!bodies)
        return {json::Object{{"stopped", {true}}}};
    const auto paper = paper_of(sheet->size, sheet->portrait).value_or(kernel::Point2{});
    json::Array views;
    auto dimensions = dimensions_json(*bodies, *sheet, args, stop);
    if (!dimensions)
        return {json::Object{{"stopped", {true}}}};
    for (const auto &view : sheet->views) {
        if (stop && stop())
            return {json::Object{{"stopped", {true}}}};
        views.push_back(view_json(*bodies, *sheet, view));
    }
    const bool exported = flag_in(args, "exported").value_or(false);
    json::Array tables;
    LaidSymbols symbols;
    if (!sheet->hole_tables.empty() || !sheet->frames.empty() || model.face_marks) {
        auto page = page_of(*bodies, *sheet, stop);
        if (!page)
            return {json::Object{{"stopped", {true}}}};
        tables = to_json(lay_out(*bodies, *sheet, *page));
        symbols = symbols_on(*bodies, *sheet, *page, exported);
        if (exported)
            for (const auto &frame : sheet->frames)
                if (std::none_of(symbols.all.begin(), symbols.all.end(), [&](const auto &one) { return one.id == frame.id; }))
                    dimensions->left_out.push_back(text(frame.id));
    }
    json::Array not_shown;
    for (const auto &id : symbols.not_shown)
        not_shown.push_back(text(id));
    json::Array scales; // those a view may take (R-DRW-002 C3)
    for (const double scale : scales_for(model.units))
        scales.push_back({json::Object{{"scale", number(scale)}, {"text", text(scale_text(scale))}}});
    json::Object result{{"id", text(sheet->id)},
                         {"name", text(sheet->name)},
                         {"size", text(sheet->size)},
                         {"portrait", {sheet->portrait}},
                         {"projection", text(sheet->projection)},
                         {"layout", text(sheet->layout)},
                         {"paper", paper_json(paper)},
                         {"border", rect_json(border_of(paper))},
                         {"scale", number(sheet->scale)},
                         {"scaleText", text(scale_text(sheet->scale))},
                         {"titleBlock", title_json(title_cells(model, *sheet), paper)},
                         {"views", {std::move(views)}},
                         {"dimensions", {std::move(dimensions->drawn)}},
                         {"holeTables", {std::move(tables)}},
                         {"symbols", {to_json(symbols.all)}},
                         {"notShown", {std::move(not_shown)}},
                         {"notes", {to_json(symbols.notes)}},
                         {"scales", {std::move(scales)}},
                         {"nextLetter", text(next_letter(*sheet))},
                         {"styles", styles_json()}};
    if (exported)
        result.emplace("leftOut", json::Value{std::move(dimensions->left_out)}); // for "1 dimension needs a look" (DLG-EXPORT-03 S2)
    else if (!sheet->depth_hint_off) // R-DRW-007
        if (const auto depth = hidden_depth(*bodies, *sheet, stop)) {
            json::Object line{{"view", text(depth->view)}, {"from", point_json(depth->from)}, {"to", point_json(depth->to)}};
            if (depth->on)
                line.emplace("fromOn", to_json(*depth->on));
            result.emplace("hiddenDepth", json::Value{std::move(line)});
        }
    return {std::move(result)};
}

std::vector<NamedView> views() {
    std::vector<NamedView> all{{"sheet_plan", &read_sheet_plan_now}, {"sheet", &read_sheet_now}, {"sheets", &read_sheets}};
    for (const auto &view : dimension_views())
        all.push_back(view);
    return all;
}

std::vector<ApartView> apart_views() {
    std::vector<ApartView> all{{"sheet_plan", &read_sheet_plan}, {"sheet", &read_sheet}};
    for (const auto &view : dimension_apart_views())
        all.push_back(view);
    return all;
}

} // namespace core::drawing
