#include "core/attach/attachment.h"

#include "core/assembly/interfaces.h"
#include "core/attach/follow.h"
#include "core/attach/overlays.h"
#include "core/attach/projection.h"
#include "core/attach/sources.h"
#include "core/bodies.h"
#include "core/eval/model_turning.h"
#include "core/sketch/commands.h"
#include "core/sketch/sketch.h"
#include "core/turning/profile.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace core::attach {
namespace {

const std::string *text(const json::Value &value, std::string_view name) {
    const auto *member = value.member(name);
    return member ? member->as<std::string>() : nullptr;
}

/** Reads to_json() of a plane; nothing when it is not one. */
std::optional<kernel::Plane> plane_from(const json::Value *value) {
    if (!value)
        return {};
    const auto origin = vector_from(value->member("origin")), x = vector_from(value->member("x")),
               normal = vector_from(value->member("normal"));
    if (!origin || !x || !normal)
        return {};
    return kernel::Plane{*origin, *x, *normal};
}

/** Where a face is that was found. */
std::variant<kernel::FlatFace, std::string> on_face(const Found &found, const json::Value *at) {
    if (!found.problem.empty())
        return found.problem;
    if (found.outcome.state != naming::Outcome::State::found)
        return "There is no such face.";
    if (!at) {
        const auto face = kernel::flat_face(found.body->shape(), found.outcome.numbers);
        if (!face)
            return face.failure().reason;
        return *face;
    }
    const auto point = vector_from(at);
    if (!point)
        return "`at` must be three numbers.";
    const auto plane = kernel::tangent_plane(found.body->shape(), found.outcome.numbers.front(), *point);
    if (!plane)
        return plane.failure().reason;
    return kernel::FlatFace{*plane, 0, 0};
}

/** Where an attachment to a face is when the face was found. */
std::variant<kernel::FlatFace, std::string> on_its_face(const Found &found, const json::Value &attachment) {
    auto there = on_face(found, attachment.member("at"));
    if (auto *face = std::get_if<kernel::FlatFace>(&there))
        face->plane = shifted(face->plane, attachment.member("shift"));
    return there;
}

/** The feature whose change can move an attachment; empty for an origin plane. */
std::string source_of(const json::Value &attachment) {
    if (const auto *datum = text(attachment, "datum"))
        return *datum;
    if (const auto *blank = text(attachment, "blank")) // the body has the ID of its first step, which gives it its sizes
        return *blank;
    if (const auto *face = attachment.member("face"))
        if (const auto *feature = text(*face, "feature"))
            return *feature;
    return "";
}

} // namespace

Found find_face(const Model &model, const json::Value &attachment) {
    Found found;
    const auto name = part_name_from(attachment.member("face"));
    if (!name) {
        found.problem = "It names no plane and no face.";
        return found;
    }
    found.body = bodies_of(model)(name->feature);
    if (!found.body) {
        const auto made = shape(model, name->feature);
        found.problem = made && !*made ? "The body " + name->feature + " has no shape: " + made->failure().reason
                                       : "There is no body " + name->feature + ".";
        return found;
    }
    found.outcome = found.body->find(kernel::Part::face, *name, attachment.member("at") ? naming::Takes::one : naming::Takes::plane);
    return found;
}

kernel::Plane origin_plane(std::string_view name, double offset) {
    if (name == "front")
        return {{0, 0.0 - offset, 0}, {1, 0, 0}, {0, -1, 0}};
    if (name == "right")
        return {{offset, 0, 0}, {0, 1, 0}, {1, 0, 0}};
    return {{0, 0, offset}, {1, 0, 0}, {0, 0, 1}};
}

json::Value to_json(const kernel::Vec3 &v) { return {json::Array{{v.x}, {v.y}, {v.z}}}; }

std::optional<kernel::Vec3> vector_from(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != 3)
        return {};
    std::array<double, 3> numbers{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto *number = (*list)[i].as<double>();
        if (!number)
            return {};
        numbers[i] = *number;
    }
    return kernel::Vec3{numbers[0], numbers[1], numbers[2]};
}

json::Value to_json(const kernel::Plane &plane) {
    return {json::Object{{"origin", to_json(plane.origin)}, {"x", to_json(plane.x_axis)}, {"normal", to_json(plane.normal)}}};
}

std::shared_ptr<const Feature> feature_of(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return feature;
    return nullptr;
}

bool is_turning(const Feature &sketch) {
    const auto attachment = sketch.params.find("attachment");
    return sketch.type == "sketch" && attachment != sketch.params.end() && attachment->second.member("blank");
}

std::variant<kernel::FlatFace, std::string> on_blank(const eval::Plan &plan, const json::Value &attachment) {
    const auto *facing = text(attachment, "facing");
    const auto blank = eval::model_turning::blank_of(plan, *text(attachment, "blank"), facing ? *facing : "up");
    if (const auto *why = std::get_if<std::string>(&blank))
        return *why;
    return kernel::FlatFace{std::get<eval::model_turning::Blank>(blank).plane, 0, 0};
}

kernel::Plane shifted(kernel::Plane plane, const json::Value *shift) {
    const auto *list = shift ? shift->as<json::Array>() : nullptr;
    const auto *u = list && list->size() == 2 ? list->front().as<double>() : nullptr, *v = u ? list->back().as<double>() : nullptr;
    if (!v)
        return plane;
    const auto &x = plane.x_axis, &n = plane.normal;
    const kernel::Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    plane.origin = {plane.origin.x + *u * x.x + *v * y.x, plane.origin.y + *u * x.y + *v * y.y, plane.origin.z + *u * x.z + *v * y.z};
    return plane;
}

std::variant<kernel::FlatFace, std::string> resolve(const Model &model, const json::Value &attachment) {
    const auto offset_of = [](const json::Value &value) {
        const auto *offset = value.member("offset");
        const auto *number = offset ? offset->as<double>() : nullptr;
        return number ? *number : 0.0;
    };
    if (const auto *plane = text(attachment, "plane"))
        return kernel::FlatFace{shifted(origin_plane(*plane, offset_of(attachment)), attachment.member("shift")), 0, 0};
    if (const auto *datum = text(attachment, "datum")) {
        const auto feature = feature_of(model, *datum);
        if (!feature || feature->type != "plane")
            return "There is no datum plane " + *datum + ".";
        const json::Value settings{feature->params};
        return kernel::FlatFace{shifted(origin_plane(*text(settings, "base"), offset_of(settings)), attachment.member("shift")), 0, 0};
    }
    if (const auto *blank = text(attachment, "blank"))
        return on_blank(eval::plan_of(model, *blank), attachment);
    if (attachment.member("joint"))
        return assembly::on_joint(model, attachment);
    return on_its_face(find_face(model, attachment), attachment);
}

Model before_sketch(const Model &model, const Feature &sketch) {
    auto cut = model;
    for (auto &part : cut.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            if (part->features[i]->id != sketch.id)
                continue;
            if (part->marker && *part->marker <= i)
                return cut;
            auto shorter = std::make_shared<Part>(*part);
            shorter->marker = i;
            part = std::move(shorter);
            return cut;
        }
    return cut;
}

Place place_of(const Model &model, const Feature &sketch) {
    const auto attachment = sketch.params.find("attachment");
    if (attachment == sketch.params.end())
        return {{origin_plane("top"), 0, 0}, false};
    const auto now = resolve(before_sketch(model, sketch), attachment->second);
    if (const auto *face = std::get_if<kernel::FlatFace>(&now))
        return {*face, false};
    const auto last = sketch.params.find("lastPlane");
    const auto plane = last == sketch.params.end() ? std::nullopt : plane_from(&last->second);
    return {{plane.value_or(origin_plane("top")), 0, 0}, true};
}

bool has_changed(const Model &before, const Model &after, const std::string &feature) {
    const auto was = feature_of(before, feature), is = feature_of(after, feature);
    return was != is || (is && !is->formulas.empty() && before.parameters != after.parameters);
}

bool may_have_moved(const Changes &changes, const Model &before, const Feature &was, const Model &after, const Feature &is) {
    const auto a = was.params.find("attachment"), b = is.params.find("attachment");
    if ((a == was.params.end()) != (b == is.params.end()))
        return true;
    if (b == is.params.end())
        return false;
    if (b->second.member("joint")) {
        const auto there = resolve(before, a->second), here = resolve(after, b->second);
        const auto *then = std::get_if<kernel::FlatFace>(&there), *now = std::get_if<kernel::FlatFace>(&here);
        return !then || !now || json::write(to_json(then->plane)) != json::write(to_json(now->plane));
    }
    const auto source = source_of(b->second);
    return json::write(a->second) != json::write(b->second) || (!source.empty() && changes.reach(source, is.id));
}

namespace {

/** An attachment with what its face looks like now; nothing when it says so already, or when the face is not found. */
std::optional<json::Value> noted(const json::Value &attachment, const Found &found) {
    if (!found.body || found.outcome.state != naming::Outcome::State::found)
        return {};
    auto name = part_name_from(attachment.member("face"));
    const auto seen = found.body->looks(kernel::Part::face, found.outcome.numbers, name->path);
    if (!seen || (name->seen && *name->seen == *seen))
        return {};
    name->seen = seen;
    auto changed = *attachment.as<json::Object>();
    changed.insert_or_assign("face", to_json(*name));
    return json::Value{std::move(changed)};
}

/** A turning profile with its centre line as long as the blank is now, and what is drawn on it (R-WOOD-013 C1); nothing when it is so already. */
std::optional<Feature> on_new_length(const Model &model, const Feature &profile, const json::Value &attachment) {
    const auto &body = *text(attachment, "blank");
    const auto blank = eval::model_turning::blank_of(eval::plan_of(model, body), body, *text(attachment, "facing"));
    const auto *there = std::get_if<eval::model_turning::Blank>(&blank);
    const auto read = sketch::from_json(profile.params);
    const auto *was = std::get_if<sketch::Sketch>(&read);
    if (!there || !was || !turning::has_centre_line(*was) || std::abs(was->find(turning::CENTRE_LINE)->numbers[3] + there->length) < 1e-9)
        return {};
    auto now = *was;
    *std::ranges::find(now.entities, std::string(turning::CENTRE_LINE), &sketch::Entity::id) = turning::centre_line(there->length);
    return sketch_commands::with_drawing(profile, follow(*was, now).value_or(now));
}

bool same_place(const kernel::Vec3 &a, const kernel::Vec3 &b) {
    return std::abs(a.x - b.x) < 1e-6 && std::abs(a.y - b.y) < 1e-6 && std::abs(a.z - b.z) < 1e-6;
}

/** Where a face was that is not found, from what it looked like then; nothing when nobody has noted that. */
std::optional<kernel::Plane> plane_then(const Found &found, const json::Value &attachment) {
    const auto name = part_name_from(attachment.member("face"));
    if (!name || !name->seen)
        return {};
    const auto &looks = name->seen->looks;
    const auto *at = attachment.member("at");
    for (const auto &one : found.outcome.candidates) { // one in the very same place has the plane to the last digit
        const auto now = found.body->looks(kernel::Part::face, {one.number}, one.path);
        if (!now || now->looks.form != looks.form || !same_place(now->looks.centre, looks.centre))
            continue;
        auto taken = found;
        taken.outcome.state = naming::Outcome::State::found;
        taken.outcome.numbers = {one.number};
        if (const auto there = on_its_face(taken, attachment); const auto *face = std::get_if<kernel::FlatFace>(&there))
            return face->plane;
    }
    if (looks.form != kernel::Form::flat || !looks.direction)
        return {};
    return shifted({vector_from(at).value_or(looks.centre), kernel::level_axis(*looks.direction), *looks.direction}, attachment.member("shift"));
}

/** A sketch after a change of the model; null when nothing in it changes. */
std::shared_ptr<const Feature> settled(const Changes &changes, const Model &before, const Model &after, const std::shared_ptr<const Feature> &sketch) {
    const auto attachment = sketch->params.find("attachment");
    if (sketch->type != "sketch" || attachment == sketch->params.end())
        return nullptr;
    const auto source = source_of(attachment->second);
    if (source.empty())
        return nullptr;
    const auto *face = attachment->second.member("face");
    const bool is_new = face && !face->member("seen") && feature_of(before, sketch->id) != sketch;
    if (!is_new && !changes.reach(source, sketch->id))
        return nullptr;
    // Each model as it stood before the sketch: a later step on the body neither moves nor loses its face (R-SKT-006 C1).
    const auto now_cut = before_sketch(after, *sketch), then_cut = before_sketch(before, *sketch);
    const auto found = face ? find_face(now_cut, attachment->second) : Found{};
    const auto now = face ? on_its_face(found, attachment->second) : resolve(now_cut, attachment->second);
    const bool lost = std::holds_alternative<std::string>(now), knew = sketch->params.contains("lastPlane");
    auto copy = std::make_shared<Feature>(*sketch);
    bool changed = false;
    if (lost && !knew) {
        // What it looked like is that of the model before, when nobody has noted it yet.
        const auto there = face ? find_face(then_cut, attachment->second) : Found{};
        const auto was = face ? on_its_face(there, attachment->second) : resolve(then_cut, attachment->second);
        if (const auto *last = std::get_if<kernel::FlatFace>(&was)) {
            copy->params.insert_or_assign("lastPlane", to_json(last->plane));
            if (face && !face->member("seen"))
                if (auto with = noted(attachment->second, there))
                    copy->params.insert_or_assign("attachment", std::move(*with));
            changed = true;
        } else if (const auto place = face ? plane_then(found, attachment->second) : std::nullopt) { // it stood behind the rollback bar
            copy->params.insert_or_assign("lastPlane", to_json(*place));
            changed = true;
        }
    } else if (!lost) {
        changed = copy->params.erase("lastPlane") > 0;
        if (auto with = face ? noted(attachment->second, found) : std::nullopt) {
            copy->params.insert_or_assign("attachment", std::move(*with));
            changed = true;
        }
        if (is_turning(*copy))
            if (auto longer = on_new_length(now_cut, *copy, attachment->second)) {
                *copy = std::move(*longer);
                changed = true;
            }
    }
    return changed ? copy : nullptr;
}

} // namespace

void mark_lost(Model &model) {
    for (auto &held : model.parts) {
        std::shared_ptr<Part> part;
        for (std::size_t i = 0; i < held->features.size(); ++i) {
            const auto &sketch = *held->features[i];
            const auto attachment = sketch.params.find("attachment");
            if (sketch.type != "sketch" || attachment == sketch.params.end() || sketch.params.contains("lastPlane"))
                continue;
            const auto cut = before_sketch(model, sketch);
            if (!std::holds_alternative<std::string>(resolve(cut, attachment->second)))
                continue;
            const auto found = attachment->second.member("face") ? find_face(cut, attachment->second) : Found{};
            auto copy = std::make_shared<Feature>(sketch);
            copy->params.emplace("lastPlane", to_json(plane_then(found, attachment->second).value_or(origin_plane("top"))));
            if (!part)
                part = std::make_shared<Part>(*held);
            part->features[i] = std::move(copy);
        }
        if (part)
            held = std::move(part);
    }
    mark_lost_sources(model);
    mark_lost_overlays(model);
}

namespace {

/** Gives every sketch its place after a change; whether any of them changed. */
bool settle_places(const Model &before, Model &after) {
    bool any = false, again = true;
    for (std::size_t round = 0; again && round < after.parts.size(); ++round) { // a sketch that follows may carry the face of the next part
        again = false;
        const Changes changes(before, after);
        for (auto &part : after.parts)
            for (std::size_t i = 0; i < part->features.size(); ++i)
                if (auto sketch = settled(changes, before, after, part->features[i])) {
                    auto changed = std::make_shared<Part>(*part);
                    changed->features[i] = std::move(sketch);
                    part = std::move(changed);
                    again = any = true;
                }
    }
    return any;
}

} // namespace

void settle(const Model &before, Model &after) {
    settle_places(before, after);
    for (std::size_t round = 0; round <= after.parts.size(); ++round) { // projected edges that follow may move a face, and that the next sketch
        const auto placed = after.parts;
        follow_all(before, after);
        if (after.parts == placed || !settle_places(before, after))
            return;
    }
}

} // namespace core::attach
