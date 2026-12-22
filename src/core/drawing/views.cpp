/**
 * @file
 * The views of the module `drawing`: `sheet_plan`, where the views of a new sheet would go (R-DRW-001), `sheet`, a sheet with
 * the lines of its views on paper (R-DRW-002, R-DRW-003), and `sheets`, the list of them.
 */
#include "core/drawing/views.h"

#include "core/drawing/layout.h"
#include "core/drawing/lines.h"
#include "core/drawing/title_block.h"
#include "core/eval/evaluator.h"
#include "core/eval/key.h"
#include "core/eval/model_imports.h"
#include "core/eval/plan.h"
#include "core/history/stoppable.h"
#include "core/profiles.h"
#include "core/session.h"

#include <algorithm>
#include <atomic>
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
/** How far a centre mark or a centre line reaches past its circle or its cylinder, on paper (mm). */
constexpr double CENTRE_PAST = 2;
/** How far inside the outline of a view a line has to be to count as a feature (mm of the part). */
constexpr double INSIDE = 0.01;

/** The bodies of some parts that views show, with their keys and the box around them. */
struct Gathered {
    std::vector<kernel::Shape> shapes;
    std::vector<std::string> keys;
    kernel::Vec3 low, high;
    bool deleted = false;    ///< None of the parts is left.
    std::string failed = {}; ///< The step of a body that could not be built; empty when all are.
};

/** The bodies of a model; nothing when it was stopped. */
std::optional<eval::Results> evaluated(const Model &model, const std::function<bool()> &stop) {
    std::atomic<bool> halt{false};
    return eval::evaluate(eval::plan_of(model), history::stoppable_how(halt, stop, false));
}

bool has_part(const Model &model, const std::string &id) {
    return std::any_of(model.parts.begin(), model.parts.end(), [&](const auto &part) { return part->id == id; });
}

/** The bodies of those parts that views show (R-DRW-002 C5): no merged ones, no references unless `refs` asks for them. */
Gathered gather(const Model &model, const eval::Results &results, const std::vector<std::string> &parts, bool refs) {
    Gathered gathered;
    gathered.deleted = std::none_of(parts.begin(), parts.end(), [&](const auto &id) { return has_part(model, id); });
    bool any = false;
    for (const auto &body : eval::plan_of(model).bodies) {
        if (std::find(parts.begin(), parts.end(), body.part) == parts.end() || !body.merged_into.empty() ||
            (!refs && eval::model_imports::is_reference(body)))
            continue;
        const auto *report = results.body(body.id);
        if (!report)
            continue;
        if (!report->up_to_date && gathered.failed.empty())
            gathered.failed = report->failed;
        if (!report->solid || report->solid->mesh)
            continue;
        const auto box = kernel::bounding_box(report->solid->shape);
        if (!box)
            continue;
        gathered.shapes.push_back(report->solid->shape);
        gathered.keys.push_back(report->key ? eval::text_of(*report->key) : std::string());
        gathered.low = any ? kernel::Vec3{std::min(gathered.low.x, box->low.x), std::min(gathered.low.y, box->low.y),
                                          std::min(gathered.low.z, box->low.z)}
                           : box->low;
        gathered.high = any ? kernel::Vec3{std::max(gathered.high.x, box->high.x), std::max(gathered.high.y, box->high.y),
                                           std::max(gathered.high.z, box->high.z)}
                            : box->high;
        any = true;
    }
    return gathered;
}

kernel::Vec3 middle(const Gathered &gathered) {
    return {(gathered.low.x + gathered.high.x) / 2, (gathered.low.y + gathered.high.y) / 2, (gathered.low.z + gathered.high.z) / 2};
}

json::Value number(double value) { return json::Value{value}; }

json::Value text(std::string value) { return json::Value{std::move(value)}; }

json::Value rect_json(const Rect &rect) {
    return {json::Object{{"x", number(rect.x)}, {"y", number(rect.y)}, {"width", number(rect.width)}, {"height", number(rect.height)}}};
}

json::Value paper_json(const kernel::Point2 &paper) {
    return {json::Object{{"width", number(paper.x)}, {"height", number(paper.y)}}};
}

const std::string *text_member(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    return found ? found->as<std::string>() : nullptr;
}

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

/** A point of a view, in mm of the part, on paper. */
struct OnPaper {
    double x, y, scale;
    kernel::Point2 middle;
    kernel::Point2 at(double px, double py) const { return {x + (px - middle.x) * scale, y + (py - middle.y) * scale}; }
};

/** The numbers of a shape of a view on paper. */
std::vector<double> numbers_on_paper(const kernel::Shadow &shape, const OnPaper &paper) {
    const auto &n = shape.numbers;
    std::vector<double> result;
    const auto point = [&](std::size_t i) {
        const auto p = paper.at(n[i], n[i + 1]);
        result.push_back(p.x);
        result.push_back(p.y);
    };
    switch (shape.form) {
    case kernel::Shadow::Form::line:
        point(0);
        point(2);
        break;
    case kernel::Shadow::Form::circle:
    case kernel::Shadow::Form::arc:
        point(0);
        result.push_back(n[2] * paper.scale);
        result.insert(result.end(), n.begin() + 3, n.end());
        break;
    case kernel::Shadow::Form::ellipse:
        point(0);
        point(2);
        result.push_back(n[4] * paper.scale);
        break;
    case kernel::Shadow::Form::curve:
    case kernel::Shadow::Form::point:
        for (std::size_t i = 0; i + 1 < n.size(); i += 2)
            point(i);
        break;
    }
    return result;
}

std::string form_name(kernel::Shadow::Form form) {
    switch (form) {
    case kernel::Shadow::Form::line:
        return "line";
    case kernel::Shadow::Form::circle:
        return "circle";
    case kernel::Shadow::Form::arc:
        return "arc";
    case kernel::Shadow::Form::ellipse:
        return "ellipse";
    case kernel::Shadow::Form::curve:
        return "curve";
    case kernel::Shadow::Form::point:
        return "point";
    }
    return {};
}

json::Array numbers_json(const std::vector<double> &numbers) {
    json::Array array;
    for (const double one : numbers)
        array.push_back(number(one));
    return array;
}

/** The centre marks and centre lines of a view (R-DRW-002 C4). */
json::Array centres_json(const ViewLines &lines, const OnPaper &paper) {
    json::Array centres;
    for (const auto &axis : lines.axes) {
        if (axis.end_on) {
            const auto c = paper.at(axis.centre.x, axis.centre.y);
            centres.push_back({json::Object{{"form", text("mark")},
                                            {"numbers", {numbers_json({c.x, c.y, axis.radius * paper.scale + CENTRE_PAST})}}}});
            continue;
        }
        auto from = paper.at(axis.from.x, axis.from.y), to = paper.at(axis.to.x, axis.to.y);
        const double length = std::hypot(to.x - from.x, to.y - from.y);
        if (length <= 0)
            continue;
        const double dx = (to.x - from.x) / length * CENTRE_PAST, dy = (to.y - from.y) / length * CENTRE_PAST;
        centres.push_back({json::Object{
            {"form", text("line")}, {"numbers", {numbers_json({from.x - dx, from.y - dy, to.x + dx, to.y + dy})}}}});
    }
    return centres;
}

const Sheet *sheet_named(const Model &model, const std::string &id) {
    const auto found = std::find_if(model.sheets.begin(), model.sheets.end(), [&](const auto &one) { return one->id == id; });
    return found == model.sheets.end() ? nullptr : found->get();
}

/** A view of a sheet with its lines on paper. */
json::Value view_json(const Model &model, const eval::Results &results, const Sheet &sheet, const SheetView &view) {
    const double scale = view.scale > 0 ? view.scale : sheet.scale;
    json::Object result{{"kind", text(view.kind)},     {"x", number(view.x)},          {"y", number(view.y)},
                        {"scale", number(scale)},      {"hidden", {view.hidden}},      {"smooth", {view.smooth}},
                        {"refs", {view.refs}},         {"free", {view.free}},          {"state", text("ok")},
                        {"message", text("")},         {"lines", {json::Array{}}},     {"centres", {json::Array{}}}};
    if (const auto parent = parent_of(sheet, view.kind)) // which way a drag keeps it in line (R-DRW-002 C6)
        result["parent"] = json::Value{json::Object{{"kind", text(parent->kind)}, {"sharesX", {parent->shares_x}}}};
    if (view.scale > 0 && std::abs(view.scale - sheet.scale) > 1e-12)
        result["scaleText"] = text(scale_text(view.scale)); // beside a view whose scale differs (R-DRW-001 C5)
    const auto gathered = gather(model, results, sheet.parts, view.refs);
    const auto look = look_of(view.kind);
    if (gathered.deleted || (gathered.shapes.empty() && gathered.failed.empty())) {
        result["state"] = text("deleted");
        result["message"] = text(DELETED);
        return {std::move(result)};
    }
    if (!gathered.failed.empty()) {
        result["state"] = text("failed");
        result["message"] = text("The part could not be rebuilt at " + gathered.failed + " · Showing its last lines");
    }
    if (gathered.shapes.empty() || !look)
        return {std::move(result)};
    const auto box = seen_box(*look, gathered.low, gathered.high);
    const OnPaper paper{.x = view.x, .y = view.y, .scale = scale, .middle = seen_at(*look, middle(gathered))};
    const auto low = paper.at(box.first.x, box.first.y), high = paper.at(box.second.x, box.second.y);
    result["box"] = rect_json({.x = low.x, .y = low.y, .width = high.x - low.x, .height = high.y - low.y});
    if (!gathered.failed.empty())
        return {std::move(result)}; // the window keeps the lines it had (R-DRW-003 C6)
    const auto lines = lines_of(gathered.shapes, {.bodies = gathered.keys, .kind = view.kind, .hidden = view.hidden, .smooth = view.smooth});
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
    result["centres"] = json::Value{centres_json(**lines, paper)};
    return {std::move(result)};
}

/** How the lines are drawn on paper at every scale (R-DRW-002 C2). */
json::Value styles_json() {
    return {json::Object{
        {"visible", {json::Object{{"width", number(0.5)}}}},
        {"hidden", {json::Object{{"width", number(0.25)}, {"dash", number(3)}, {"gap", number(1.5)}}}},
        {"centre", {json::Object{{"width", number(0.25)}, {"dash", number(12)}, {"gap", number(3)}, {"dot", number(2)}}}}}};
}

json::Value title_json(const Model &model, const Sheet &sheet, const kernel::Point2 &paper) {
    const auto block = title_block_of(paper);
    const auto cells = title_cells(model, sheet);
    json::Array list;
    const std::size_t across = 4;
    const double height = block.height / 2;
    const std::vector<double> widths{60, 50, 30, 30};
    for (std::size_t i = 0; i < cells.size(); ++i) {
        double x = block.x;
        for (std::size_t j = 0; j < i % across; ++j)
            x += widths[j];
        const double y = block.y + (i < across ? height : 0);
        list.push_back({json::Object{{"cell", text(cells[i].cell)},
                                     {"label", text(cells[i].label)},
                                     {"text", text(cells[i].text)},
                                     {"typed", {cells[i].typed}},
                                     {"rect", rect_json({.x = x, .y = y, .width = widths[i % across], .height = height})}}});
    }
    return {json::Object{{"rect", rect_json(block)}, {"cells", {std::move(list)}}}};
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
    const auto results = evaluated(model, stop);
    if (!results)
        return {json::Object{{"stopped", {true}}}};
    const auto paper = paper_of(sheet->size, sheet->portrait).value_or(kernel::Point2{});
    json::Array views;
    for (const auto &view : sheet->views) {
        if (stop && stop())
            return {json::Object{{"stopped", {true}}}};
        views.push_back(view_json(model, *results, *sheet, view));
    }
    json::Array scales; // those a view may take (R-DRW-002 C3)
    for (const double scale : scales_for(model.units))
        scales.push_back({json::Object{{"scale", number(scale)}, {"text", text(scale_text(scale))}}});
    return {json::Object{{"id", text(sheet->id)},
                         {"name", text(sheet->name)},
                         {"size", text(sheet->size)},
                         {"portrait", {sheet->portrait}},
                         {"projection", text(sheet->projection)},
                         {"layout", text(sheet->layout)},
                         {"paper", paper_json(paper)},
                         {"border", rect_json(border_of(paper))},
                         {"scale", number(sheet->scale)},
                         {"scaleText", text(scale_text(sheet->scale))},
                         {"titleBlock", title_json(model, *sheet, paper)},
                         {"views", {std::move(views)}},
                         {"scales", {std::move(scales)}},
                         {"styles", styles_json()}}};
}

std::vector<NamedView> views() {
    return {{"sheet_plan", &read_sheet_plan_now}, {"sheet", &read_sheet_now}, {"sheets", &read_sheets}};
}

std::vector<ApartView> apart_views() { return {{"sheet_plan", &read_sheet_plan}, {"sheet", &read_sheet}}; }

} // namespace core::drawing
