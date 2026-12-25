#include "core/drawing/shown.h"

#include "core/drawing/lines.h"
#include "core/eval/key.h"
#include "core/eval/model_imports.h"
#include "core/eval/plan.h"
#include "core/history/stoppable.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {

std::optional<eval::Results> evaluated(const Model &model, const std::function<bool()> &stop) {
    std::atomic<bool> halt{false};
    return eval::evaluate(eval::plan_of(model), history::stoppable_how(halt, stop, false));
}

bool has_part(const Model &model, const std::string &id) {
    return std::any_of(model.parts.begin(), model.parts.end(), [&](const auto &part) { return part->id == id; });
}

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
        gathered.ids.push_back(body.id);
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

const Sheet *sheet_named(const Model &model, const std::string &id) {
    const auto found = std::find_if(model.sheets.begin(), model.sheets.end(), [&](const auto &one) { return one->id == id; });
    return found == model.sheets.end() ? nullptr : found->get();
}

OnPaper paper_of(const Sheet &sheet, const SheetView &view, const kernel::Look &look, const Gathered &gathered) {
    return {.x = view.x, .y = view.y, .scale = view.scale > 0 ? view.scale : sheet.scale, .middle = seen_at(look, middle(gathered))};
}

} // namespace core::drawing
