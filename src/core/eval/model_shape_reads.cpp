/**
 * @file
 * What plan_of() takes from a revolve, a sweep and a loft beside their sizes (R-FEAT-005 to R-FEAT-007). It reads the
 * model and the plan, and evaluates no shape.
 */
#include "core/eval/model_shapes.h"

#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_shapes {

using model_steps::refuse;
using model_steps::text_of;

namespace {

json::Value numbers(std::initializer_list<double> list) {
    json::Array array;
    for (const double number : list)
        array.emplace_back(number);
    return {std::move(array)};
}

/** The sketch a feature names, or null and a problem. */
std::shared_ptr<const core::Feature> drawing_of(Step &step, const core::Model &model, const std::string *id) {
    if (!id) {
        refuse(step, kernel::Error::bad_input, "It names no sketch.");
        return nullptr;
    }
    auto drawing = core::attach::feature_of(model, *id);
    if (!drawing || drawing->type != "sketch") {
        refuse(step, kernel::Error::lost_reference, "There is no sketch " + *id + ".");
        return nullptr;
    }
    if (drawing->suppressed) {
        refuse(step, kernel::Error::lost_reference, drawing->name + " is suppressed."); // R-HIST-009 C3
        return nullptr;
    }
    return drawing;
}

/** Where a sketch lies, into references under a prefix, and the body of its face into `uses`. */
void take_plane_as(Step &step, const core::Model &model, const Plan &plan, const core::Feature &drawing, const std::string &prefix) {
    Step alone{step.id, step.name, step.type, {}, {}};
    model_steps::take_plane(alone, model, drawing);
    if (alone.problem)
        refuse(step, alone.problem->error, alone.problem->reason);
    for (const auto &[key, text] : alone.references)
        step.references[prefix + key] = text;
    if (const auto body = alone.references.find("sketchBody"); body != alone.references.end())
        model_steps::use(step, plan, body->second);
}

/** The operation, and for Join, Cut and Intersect the body: as named, else the one the sketch lies on, else the last. */
void take_operation(Step &step, const json::Object &params, const Plan &plan, std::string_view part) {
    const auto *operation = text_of(params, "operation");
    step.references["operation"] = operation ? *operation : "new_body";
    if (step.references["operation"] == "new_body")
        return;
    std::string body;
    if (const auto *named = text_of(params, "body"))
        body = *named;
    else if (step.references.contains("sketchBody"))
        body = step.references["sketchBody"];
    else
        body = model_steps::last_body(plan, part);
    step.references["body"] = body;
    // A face it took before the body was known may be on the body it works on: that one is not among those it uses.
    std::erase(step.uses, body);
}

using Point = sketch::Vec;

/** A cubic piece of a curve from a to b as four Bézier points, from its points at 0, a third, two thirds and 1. */
json::Value cubic_json(const sketch::Curve &curve, double a, double b) {
    const auto p0 = curve.at(a), p1 = curve.at(a + (b - a) / 3), p2 = curve.at(a + 2 * (b - a) / 3), p3 = curve.at(b);
    const auto mix = [](double w0, Point q0, double w1, Point q1, double w2, Point q2, double w3, Point q3) {
        return Point{(w0 * q0.x + w1 * q1.x + w2 * q2.x + w3 * q3.x) / 6, (w0 * q0.y + w1 * q1.y + w2 * q2.y + w3 * q3.y) / 6};
    };
    const auto c1 = mix(-5, p0, 18, p1, -9, p2, 2, p3), c2 = mix(2, p0, -9, p1, 18, p2, -5, p3);
    return numbers({p0.x, p0.y, c1.x, c1.y, c2.x, c2.y, p3.x, p3.y});
}

/** The curves of a path or a guide, for references; null, and a problem, when one cannot be taken. */
json::Value strokes_json(Step &step, const core::Feature &drawing, const json::Value *ids) {
    const auto read = sketch::from_json(drawing.params);
    if (const auto *problem = std::get_if<std::string>(&read)) {
        refuse(step, kernel::Error::bad_input, "The sketch " + drawing.id + " cannot be read: " + *problem);
        return {};
    }
    const auto &drawn = std::get<sketch::Sketch>(read);
    const auto *list = ids ? ids->as<json::Array>() : nullptr;
    if (!list || list->empty()) {
        refuse(step, kernel::Error::bad_input, "It names no curve of the sketch " + drawing.id + ".");
        return {};
    }
    json::Array strokes;
    for (const auto &id : *list) {
        const auto *text = id.as<std::string>();
        const auto *entity = text ? drawn.find(*text) : nullptr;
        if (!entity || entity->kind == sketch::Kind::point) {
            refuse(step, kernel::Error::lost_reference,
                   "The curve " + (text ? *text : std::string("?")) + " of " + drawing.name + " is not there any longer.");
            return {};
        }
        for (const auto &curve : sketch::curves_of(drawn, *entity)) {
            if (curve.cubic) {
                strokes.emplace_back(json::Object{{"id", {*text}}, {"cubic", cubic_json(curve, curve.from, curve.to)}});
                continue;
            }
            if (curve.straight) {
                const auto a = curve.at(curve.from), b = curve.at(curve.to);
                strokes.emplace_back(json::Object{{"id", {*text}}, {"line", numbers({a.x, a.y, b.x, b.y})}});
                continue;
            }
            const double along = std::hypot(curve.along.x, curve.along.y), across = std::hypot(curve.across.x, curve.across.y);
            if (std::abs(along - across) > 1e-9 * std::max(1.0, along)) {
                refuse(step, kernel::Error::bad_input, "A path cannot follow an ellipse yet: " + *text + ".");
                return {};
            }
            // A whole circle is two halves: an arc is given by three points.
            const int halves = curve.closed() ? 2 : 1;
            const double span = (curve.to - curve.from) / halves;
            for (int half = 0; half < halves; ++half) {
                const double from = curve.from + half * span;
                const auto a = curve.at(from), m = curve.at(from + span / 2), b = curve.at(from + span);
                strokes.emplace_back(json::Object{{"id", {*text}}, {"arc", numbers({a.x, a.y, m.x, m.y, b.x, b.y})}});
            }
        }
    }
    return {std::move(strokes)};
}

/** A face that a feature names, into references as `<as>Body` and `<as>`, and its body into `uses`. */
void take_face(Step &step, const json::Object &params, const Plan &plan, const std::string &name) {
    const auto given = params.find(name);
    if (given == params.end())
        return;
    const auto face = core::attach::part_name_from(&given->second);
    if (!face)
        return refuse(step, kernel::Error::bad_input, name + " names no face.");
    step.references[name + "Body"] = face->feature;
    step.references[name] = face->path;
    model_steps::use(step, plan, face->feature);
}

/** A line of a sketch, or its x or y axis, as [x0, y0, x1, y1]; the only construction line when none is named. */
std::optional<json::Value> axis_json(Step &step, const core::Feature &drawing, const std::string *named) {
    if (named && *named == "x")
        return numbers({0, 0, 1, 0});
    if (named && *named == "y")
        return numbers({0, 0, 0, 1});
    const auto read = sketch::from_json(drawing.params);
    if (const auto *problem = std::get_if<std::string>(&read)) {
        refuse(step, kernel::Error::bad_input, "The sketch " + drawing.id + " cannot be read: " + *problem);
        return std::nullopt;
    }
    const auto &drawn = std::get<sketch::Sketch>(read);
    const sketch::Entity *line = nullptr;
    if (named) {
        line = drawn.find(*named);
        if (!line) {
            refuse(step, kernel::Error::lost_reference, "The axis " + *named + " of " + drawing.name + " is not there any longer.");
            return std::nullopt;
        }
    } else {
        int found = 0;
        for (const auto &entity : drawn.entities)
            if (entity.kind == sketch::Kind::line && entity.construction && ++found == 1)
                line = &entity;
        if (found != 1) {
            refuse(step, kernel::Error::bad_input, "It has no axis: name a line of the sketch, or x or y.");
            return std::nullopt;
        }
    }
    if (line->kind != sketch::Kind::line) {
        refuse(step, kernel::Error::axis_not_in_plane, "The axis must be a straight line: " + line->id + ".");
        return std::nullopt;
    }
    const auto curve = sketch::curve_of(*line);
    const auto a = curve.at(curve.from), b = curve.at(curve.to);
    return numbers({a.x, a.y, b.x, b.y});
}

} // namespace

void read_revolve(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto angle = params.find("angle");
    const auto *degrees = angle == params.end() ? nullptr : angle->second.as<double>();
    step.values["angle"] = degrees ? *degrees : 360;
    const auto drawing = drawing_of(step, model, text_of(params, "sketch"));
    if (!drawing)
        return;
    model_steps::take_regions(step, feature, *drawing);
    take_plane_as(step, model, plan, *drawing, "");
    take_operation(step, params, plan, part);
    if (const auto axis = axis_json(step, *drawing, text_of(params, "axis")))
        step.references["axis"] = json::write(*axis);
}

void read_sweep(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    if (const auto upright = params.find("upright"); upright != params.end())
        if (const auto *on = upright->second.as<bool>(); on && *on)
            step.references["upright"] = "yes";
    if (!params.contains("diameter")) {
        const auto drawing = drawing_of(step, model, text_of(params, "sketch"));
        if (!drawing)
            return;
        model_steps::take_regions(step, feature, *drawing);
        take_plane_as(step, model, plan, *drawing, "");
    }
    const auto path = params.find("path");
    const auto *of = path == params.end() ? nullptr : path->second.member("sketch");
    const auto drawn = drawing_of(step, model, of ? of->as<std::string>() : nullptr);
    if (!drawn)
        return;
    take_plane_as(step, model, plan, *drawn, "path.");
    auto strokes = strokes_json(step, *drawn, path->second.member("curves"));
    if (strokes.as<json::Array>())
        step.references["path"] = json::write(strokes);
    take_face(step, params, plan, "followFace");
    take_operation(step, params, plan, part);
}

void read_loft(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto profiles = params.find("profiles");
    const auto *list = profiles == params.end() ? nullptr : profiles->second.as<json::Array>();
    if (!list || list->size() < 2)
        return refuse(step, kernel::Error::bad_input, "A loft takes two profiles or more.");
    for (std::size_t i = 0; i < list->size(); ++i) {
        const auto &entry = (*list)[i];
        const auto *sketch = entry.member("sketch");
        const auto drawing = drawing_of(step, model, sketch ? sketch->as<std::string>() : nullptr);
        if (!drawing)
            return;
        const auto *region = entry.member("region");
        auto regions = model_steps::regions_json(step, *drawing, region ? json::Array{*region} : json::Array{});
        if (!regions.as<json::Array>())
            return;
        const auto prefix = "profile-" + std::to_string(i + 1);
        step.references[prefix] = json::write(regions);
        take_plane_as(step, model, plan, *drawing, prefix + ".");
    }
    step.values["profiles"] = static_cast<double>(list->size());
    const auto guides = params.find("guides");
    const auto *rails = guides == params.end() ? nullptr : guides->second.as<json::Array>();
    for (std::size_t i = 0; rails && i < rails->size(); ++i) {
        const auto &entry = (*rails)[i];
        const auto *sketch = entry.member("sketch");
        const auto drawing = drawing_of(step, model, sketch ? sketch->as<std::string>() : nullptr);
        if (!drawing)
            return;
        const auto prefix = "guide-" + std::to_string(i + 1);
        auto strokes = strokes_json(step, *drawing, entry.member("curves"));
        if (!strokes.as<json::Array>())
            return;
        step.references[prefix] = json::write(strokes);
        take_plane_as(step, model, plan, *drawing, prefix + ".");
    }
    step.values["guides"] = rails ? static_cast<double>(rails->size()) : 0;
    // Join, Cut and Intersect work on the body that the first profile lies on, else on the last one.
    const auto first = step.references.find("profile-1.sketchBody");
    if (first != step.references.end())
        step.references["sketchBody"] = first->second;
    take_operation(step, params, plan, part);
    step.references.erase("sketchBody");
}

} // namespace eval::model_shapes
