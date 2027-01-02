/**
 * @file
 * What plan_of() takes from an extrude and a push-pull beside their sizes (R-FEAT-002, R-FEAT-003). It reads the model
 * and the plan, and evaluates no shape. The readers that revolve, sweep and loft share with it (numbers(), drawing_of(),
 * take_plane_as(), take_drawing_regions(), take_body()) are here too.
 */
#include "core/eval/model_steps.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/eval/model_shells.h"
#include "core/naming/names.h"
#include "core/params/conditions.h"
#include "core/sketch/corners.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_steps {

const std::string *text_of(const json::Object &params, std::string_view name) {
    const auto found = params.find(std::string(name));
    return found == params.end() ? nullptr : found->second.as<std::string>();
}

void refuse(Step &step, kernel::Error error, std::string reason) {
    if (!step.problem)
        step.problem = kernel::Failure{error, std::move(reason)};
}

json::Value numbers(std::initializer_list<double> list) {
    json::Array array;
    for (const double number : list)
        array.emplace_back(number);
    return {std::move(array)};
}

namespace {

/** A piece of a region as the kernel takes it, or why it cannot be one. */
std::variant<json::Value, std::string> piece_json(const sketch::Piece &piece, bool alone) {
    const auto &curve = piece.curve;
    json::Object made{{"id", {piece.entity}}};
    if (curve.straight && !curve.cubic) {
        const auto a = curve.at(piece.from), b = curve.at(piece.to);
        made.emplace("line", numbers({a.x, a.y, b.x, b.y}));
        return json::Value{std::move(made)};
    }
    const double along = std::hypot(curve.along.x, curve.along.y), across = std::hypot(curve.across.x, curve.across.y);
    if (!curve.round() || std::abs(along - across) > 1e-9 * std::max(1.0, along) ||
        std::abs(sketch::dot(curve.along, curve.across)) > 1e-9 * std::max(1.0, along * across))
        return "A profile cannot be an ellipse or a spline yet: " + piece.entity + ".";
    if (alone && std::abs(std::abs(piece.to - piece.from) - 2 * std::numbers::pi) < 1e-9) {
        made.emplace("circle", numbers({curve.middle.x, curve.middle.y, along}));
        return json::Value{std::move(made)};
    }
    const auto a = curve.at(piece.from), m = curve.at((piece.from + piece.to) / 2), b = curve.at(piece.to);
    made.emplace("arc", numbers({a.x, a.y, m.x, m.y, b.x, b.y}));
    return json::Value{std::move(made)};
}

/** The letters of a text as regions of their own, each named after its text and its place in it. */
void add_letters(json::Array &regions, const sketch::Region &text) {
    for (std::size_t i = 0; i < text.letters.size(); ++i) {
        const auto name = text.name + "." + std::to_string(i + 1);
        json::Array outlines;
        const auto add = [&](const kernel::Outline &outline) {
            const auto of = name + "." + std::to_string(outlines.size()) + ".";
            json::Array pieces;
            for (const auto &curve : outline) {
                json::Object piece{{"id", {of + std::to_string(pieces.size())}}};
                if (const auto *line = std::get_if<kernel::Line>(&curve)) {
                    piece.emplace("line", numbers({line->from.x, line->from.y, line->to.x, line->to.y}));
                } else if (const auto *arc = std::get_if<kernel::Arc>(&curve)) {
                    piece.emplace("arc", numbers({arc->from.x, arc->from.y, arc->through.x, arc->through.y, arc->to.x, arc->to.y}));
                } else if (const auto *circle = std::get_if<kernel::Circle>(&curve)) {
                    piece.emplace("circle", numbers({circle->centre.x, circle->centre.y, circle->radius}));
                } else {
                    const auto &free = std::get<kernel::Bezier>(curve);
                    json::Array all;
                    for (const auto &pole : free.poles) {
                        all.emplace_back(pole.x);
                        all.emplace_back(pole.y);
                    }
                    for (const double weight : free.weights)
                        all.emplace_back(weight);
                    piece.emplace("bezier", json::Value{std::move(all)});
                }
                pieces.emplace_back(std::move(piece));
            }
            outlines.emplace_back(std::move(pieces));
        };
        add(text.letters[i].outer);
        for (const auto &hole : text.letters[i].holes)
            add(hole);
        regions.emplace_back(json::Object{{"name", {naming::region({name})}}, {"outlines", {std::move(outlines)}}});
    }
}

} // namespace

json::Value regions_json(Step &step, const core::Feature &drawing, const json::Array &names) {
    const auto read = sketch::from_json(drawing.params);
    if (const auto *problem = std::get_if<std::string>(&read)) {
        refuse(step, kernel::Error::bad_input, "The sketch " + drawing.id + " cannot be read: " + *problem);
        return {};
    }
    const auto found = sketch::regions(std::get<sketch::Sketch>(read));
    if (names.empty()) {
        refuse(step, kernel::Error::bad_input, "It names no region of the sketch " + drawing.id + ".");
        return {};
    }
    json::Array regions;
    for (const auto &name : names) {
        const auto *text = name.as<std::string>();
        const auto region = std::find_if(found.list.begin(), found.list.end(),
                                         [&](const sketch::Region &one) { return text && one.name == *text; });
        if (region == found.list.end()) {
            auto reason = "The region " + (text ? *text : std::string("?")) + " of " + drawing.name + " is not there any longer.";
            if (sketch::corners_limited(std::get<sketch::Sketch>(read)))
                reason += " Its corners are larger than fits: make them smaller, or the sketch larger.";
            refuse(step, kernel::Error::lost_reference, reason);
            return {};
        }
        if (!region->letters.empty()) {
            add_letters(regions, *region);
            continue;
        }
        json::Array outlines;
        std::vector<std::string> outer;
        for (const auto &pieces : region->pieces) {
            json::Array outline;
            for (const auto &piece : pieces) {
                auto made = piece_json(piece, pieces.size() == 1);
                if (const auto *problem = std::get_if<std::string>(&made)) {
                    refuse(step, kernel::Error::bad_input, *problem);
                    return {};
                }
                outline.push_back(std::move(std::get<json::Value>(made)));
                if (outlines.empty())
                    outer.push_back(piece.entity);
            }
            outlines.emplace_back(std::move(outline));
        }
        regions.emplace_back(json::Object{{"name", {naming::region(outer)}}, {"outlines", {std::move(outlines)}}});
    }
    return {std::move(regions)};
}

/** The regions of the sketch that the extrude names, for references["regions"]. */
void take_regions(Step &step, const core::Feature &feature, const core::Feature &drawing) {
    const auto wanted = feature.params.find("regions");
    const auto *names = wanted == feature.params.end() ? nullptr : wanted->second.as<json::Array>();
    auto regions = regions_json(step, drawing, names ? *names : json::Array{});
    if (regions.as<json::Array>())
        step.references["regions"] = json::write(regions);
}

/** The last body of a part in the plan; empty when it has none yet. */
std::string last_body(const Plan &plan, std::string_view part) {
    for (auto body = plan.bodies.rbegin(); body != plan.bodies.rend(); ++body)
        if (body->part == part)
            return body->id;
    return {};
}

namespace {

/** Whether a step's ID stands on more than one body, as a split's does (R-FEAT-021). */
bool on_several(const Plan &plan, const std::string &id) {
    int bodies = 0;
    for (const auto &body : plan.bodies)
        bodies += std::any_of(body.steps.begin(), body.steps.end(), [&](const Step &step) { return step.id == id; }) ? 1 : 0;
    return bodies > 1;
}

} // namespace

/**
 * The last step of a body that comes before a sketch in their part: the body as the sketch found its face. Empty when the
 * body is in another part, or has no such step.
 */
std::string last_before(const Plan &plan, const core::Model &model, const std::string &body, const core::Feature &drawing) {
    const auto *on = body_in(plan, body);
    if (!on)
        return {};
    for (const auto &part : model.parts) {
        if (part->id != on->part)
            continue;
        const auto &features = part->features;
        const auto sketch = std::find_if(features.begin(), features.end(), [&](const auto &one) { return one->id == drawing.id; });
        if (sketch == features.end())
            return {};
        for (auto step = on->steps.rbegin(); step != on->steps.rend(); ++step)
            if (!step->suppressed &&
                std::any_of(features.begin(), sketch, [&](const auto &one) { return one->id == step->id; }))
                return on_several(plan, step->id) ? step->id + "@" + body : step->id;
    }
    return {};
}

namespace {

/** Adds a step to Step::after, unless it is there. */
void add_after(Step &step, std::string id) {
    if (std::find(step.after.begin(), step.after.end(), id) == step.after.end())
        step.after.push_back(std::move(id));
}

} // namespace

/** Where the sketch lies: a plane now, or the face of a body that is found when the step is computed. */
void take_plane(Step &step, const core::Model &model, const Plan &plan, const core::Feature &drawing) {
    const auto attachment = drawing.params.find("attachment");
    if (attachment == drawing.params.end()) {
        step.references["plane"] = json::write(core::attach::to_json(core::attach::origin_plane("top")));
        return;
    }
    if (const auto last = drawing.params.find("lastPlane"); last != drawing.params.end())
        step.references["plane"] = json::write(last->second); // when the face is gone (R-SKT-006 C3)
    if (const auto face = core::attach::part_name_from(attachment->second.member("face"))) {
        step.references["sketchBody"] = face->feature;
        step.references["sketchFace"] = face->path;
        if (const auto *at = attachment->second.member("at"))
            step.references["sketchAt"] = json::write(*at);
        if (const auto *shift = attachment->second.member("shift"))
            step.references["sketchShift"] = json::write(*shift);
        // Found as the body was when the sketch was drawn, not as later steps left it (R-SKT-006 C1, #276).
        if (auto after = last_before(plan, model, face->feature, drawing); !after.empty()) {
            step.references["sketchAfter"] = after;
            add_after(step, std::move(after));
        }
        return;
    }
    // The axis of a blank (R-WOOD-013 C1) from the plan so far, which asks for no other plan.
    const auto now = attachment->second.member("blank") ? core::attach::on_blank(plan, attachment->second) : core::attach::resolve(model, attachment->second);
    if (const auto *flat = std::get_if<kernel::FlatFace>(&now))
        step.references["plane"] = json::write(core::attach::to_json(flat->plane));
    else if (!step.references.contains("plane"))
        refuse(step, kernel::Error::lost_reference, std::get<std::string>(now));
}

/** Adds a body that the step takes a face from to `uses`, unless it is the one it works on. */
void use(Step &step, const Plan &plan, const std::string &body) {
    const auto target = step.references.find("body");
    if (body.empty() || (target != step.references.end() && target->second == body) ||
        std::find(step.uses.begin(), step.uses.end(), body) != step.uses.end())
        return;
    if (!body_in(plan, body))
        return refuse(step, kernel::Error::lost_reference, "The body " + body + " is not before it.");
    step.uses.push_back(body);
}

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
    if (core::params::is_off(model, *drawing)) { // not built, and no failure (R-PRM-012 C4)
        step.because = drawing->name;
        return nullptr;
    }
    return drawing;
}

void take_plane_as(Step &step, const core::Model &model, const Plan &plan, const core::Feature &drawing, const std::string &prefix) {
    Step alone{step.id, step.name, step.type, {}, {}};
    take_plane(alone, model, plan, drawing);
    if (alone.problem)
        refuse(step, alone.problem->error, alone.problem->reason);
    for (auto &after : alone.after)
        add_after(step, std::move(after));
    for (const auto &[key, text] : alone.references)
        step.references[prefix + key] = text;
    if (const auto body = alone.references.find("sketchBody"); body != alone.references.end())
        use(step, plan, body->second);
}

std::shared_ptr<const core::Feature> take_drawing_regions(Step &step, const core::Feature &feature, const core::Model &model,
                                                          const Plan &plan) {
    auto drawing = drawing_of(step, model, text_of(feature.params, "sketch"));
    if (!drawing)
        return nullptr;
    take_regions(step, feature, *drawing);
    take_plane_as(step, model, plan, *drawing, "");
    return drawing;
}

std::string take_body(Step &step, const json::Object &params, const Plan &plan, std::string_view part) {
    std::string body;
    if (const auto *named = text_of(params, "body"))
        body = *named;
    else if (const auto on = step.references.find("sketchBody"); on != step.references.end())
        body = on->second;
    else
        body = last_body(plan, part);
    step.references["body"] = body;
    return body;
}

void read_extrude(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto *operation = text_of(params, "operation");
    step.references["operation"] = operation ? *operation : "new_body";
    if (const auto *direction = text_of(params, "direction"))
        step.references["direction"] = *direction;
    if (const auto reverse = params.find("reverse"); reverse != params.end())
        if (const auto *on = reverse->second.as<bool>(); on && *on)
            step.references["reverse"] = "yes";
    if (const auto taper = params.find("taper"); taper != params.end())
        if (const auto *degrees = taper->second.as<double>(); degrees && *degrees != 0)
            step.values["taper"] = *degrees;
    const auto *sketch_id = text_of(params, "sketch");
    if (!sketch_id)
        return; // a block, as before there were sketches
    const auto drawing = drawing_of(step, model, sketch_id);
    if (!drawing)
        return;
    take_regions(step, feature, *drawing);
    take_plane(step, model, plan, *drawing);
    if (step.references["operation"] != "new_body")
        take_body(step, params, plan, part);
    if (const auto *extent = text_of(params, "extent"); extent && *extent == "layers") { // R-FEAT-014 C4
        const auto depth = step.references["operation"] == "cut" ? model_shells::through_layers(plan, step.references["body"]) : std::nullopt;
        if (!depth)
            return refuse(step, kernel::Error::bad_input, "Through all layers cuts a body with a shell of two layers.");
        step.values["distance"] = *depth;
    }
    if (const auto to = params.find("toFace"); to != params.end()) {
        const auto face = core::attach::part_name_from(&to->second);
        if (!face)
            return refuse(step, kernel::Error::bad_input, "toFace names no face.");
        step.references["toFaceBody"] = face->feature;
        step.references["toFace"] = face->path;
    }
    use(step, plan, step.references.contains("sketchBody") ? step.references["sketchBody"] : "");
    use(step, plan, step.references.contains("toFaceBody") ? step.references["toFaceBody"] : "");
}

void place_extrude(Plan &plan, Step step, std::string_view part) {
    const auto operation = step.references.find("operation");
    if (operation == step.references.end() || operation->second == "new_body")
        return own_body(plan, std::move(step), part);
    onto_body(plan, std::move(step), part);
}

void read_push_pull(Step &step, const core::Feature &feature, const core::Model &, const Plan &, std::string_view) {
    const auto faces = feature.params.find("faces");
    const auto *list = faces == feature.params.end() ? nullptr : faces->second.as<json::Array>();
    if (!list || list->empty())
        return refuse(step, kernel::Error::bad_input, "It names no face to move.");
    for (const auto &entry : *list) {
        const auto face = core::attach::part_name_from(&entry);
        if (!face)
            return refuse(step, kernel::Error::bad_input, "A face is not named as {\"feature\", \"path\"}.");
        if (step.references.contains("body") && step.references["body"] != face->feature)
            return refuse(step, kernel::Error::bad_input, "Its faces are on different bodies.");
        step.references["body"] = face->feature;
        step.picks.push_back({kernel::Part::face, face->path,
                              face->seen ? std::optional<naming::Fingerprint>(*face->seen) : std::nullopt, naming::Takes::several});
    }
}

} // namespace eval::model_steps
