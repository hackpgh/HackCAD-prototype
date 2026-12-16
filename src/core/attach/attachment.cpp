#include "core/attach/attachment.h"

#include "core/attach/projection.h"
#include "core/bodies.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace core::attach {
namespace {

/** A side of an extruded rectangle: the part of its name after the ID of the step, and where it faces. */
struct Side {
    const char *role;
    kernel::Vec3 normal;
};

/**
 * The sides of what core::shape() makes, whose outline is drawn line by line from the corner at the origin. The normal
 * belongs to the definition, not to the kernel: each side has another one, whatever the sizes are.
 */
constexpr std::array<Side, 6> SIDES{{{"profile/start", {0, 0, -1}},
                                     {"profile/end", {0, 0, 1}},
                                     {"line-1/side", {0, -1, 0}},
                                     {"line-2/side", {1, 0, 0}},
                                     {"line-3/side", {0, 1, 0}},
                                     {"line-4/side", {-1, 0, 0}}}};

bool same_way(const kernel::Vec3 &a, const kernel::Vec3 &b) {
    return std::abs(a.x - b.x) < 1e-6 && std::abs(a.y - b.y) < 1e-6 && std::abs(a.z - b.z) < 1e-6;
}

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

std::variant<kernel::FlatFace, std::string> on_face(const Model &model, const FaceName &name, const json::Value *at) {
    const auto body = shape(model, name.feature);
    if (!body)
        return "There is no body " + name.feature + ".";
    if (!*body)
        return "The body " + name.feature + " has no shape: " + body->failure().reason;
    const auto number = find(**body, name);
    if (!number)
        return "There is no face " + name.path + ".";
    if (!at) {
        const auto face = kernel::flat_face(**body, *number);
        if (!face)
            return face.failure().reason;
        return *face;
    }
    const auto point = vector_from(at);
    if (!point)
        return "`at` must be three numbers.";
    const auto plane = kernel::tangent_plane(**body, *number, *point);
    if (!plane)
        return plane.failure().reason;
    return kernel::FlatFace{*plane, 0, 0};
}

/** The feature whose change can move an attachment; empty for an origin plane. */
std::string source_of(const json::Value &attachment) {
    if (const auto *datum = text(attachment, "datum"))
        return *datum;
    if (const auto *face = attachment.member("face"))
        if (const auto *feature = text(*face, "feature"))
            return *feature;
    return "";
}

} // namespace

json::Value to_json(const FaceName &name) { return {json::Object{{"feature", {name.feature}}, {"path", {name.path}}}}; }

std::optional<FaceName> name_of(const kernel::Shape &shape, const std::string &body, std::uint32_t face) {
    const auto flat = kernel::flat_face(shape, face);
    if (!flat)
        return {};
    for (const auto &side : SIDES)
        if (same_way(side.normal, flat->plane.normal)) {
            FaceName name{body, body + "/" + side.role};
            // Two faces with one name would be a shape that this does not know how to name.
            return find(shape, name) == face ? std::optional(std::move(name)) : std::nullopt;
        }
    return {};
}

std::optional<std::uint32_t> find(const kernel::Shape &shape, const FaceName &name) {
    const auto side = std::find_if(SIDES.begin(), SIDES.end(),
                                   [&](const Side &s) { return name.path == name.feature + "/" + s.role; });
    const auto size = kernel::measure(shape);
    if (side == SIDES.end() || !size)
        return {};
    std::optional<std::uint32_t> found;
    for (std::uint32_t i = 1; i <= static_cast<std::uint32_t>(size->faces); ++i) {
        const auto flat = kernel::flat_face(shape, i);
        if (!flat || !same_way(flat->plane.normal, side->normal))
            continue;
        if (found)
            return {};
        found = i;
    }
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

std::variant<kernel::FlatFace, std::string> resolve(const Model &model, const json::Value &attachment) {
    const auto offset_of = [](const json::Value &value) {
        const auto *offset = value.member("offset");
        const auto *number = offset ? offset->as<double>() : nullptr;
        return number ? *number : 0.0;
    };
    if (const auto *plane = text(attachment, "plane"))
        return kernel::FlatFace{origin_plane(*plane, offset_of(attachment)), 0, 0};
    if (const auto *datum = text(attachment, "datum")) {
        const auto feature = feature_of(model, *datum);
        if (!feature || feature->type != "plane")
            return "There is no datum plane " + *datum + ".";
        const json::Value settings{feature->params};
        return kernel::FlatFace{origin_plane(*text(settings, "base"), offset_of(settings)), 0, 0};
    }
    const auto *face = attachment.member("face");
    const auto *feature = face ? text(*face, "feature") : nullptr, *path = face ? text(*face, "path") : nullptr;
    if (!feature || !path)
        return "It names no plane and no face.";
    return on_face(model, {*feature, *path}, attachment.member("at"));
}

Place place_of(const Model &model, const Feature &sketch) {
    const auto attachment = sketch.params.find("attachment");
    if (attachment == sketch.params.end())
        return {{origin_plane("top"), 0, 0}, false};
    const auto now = resolve(model, attachment->second);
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

bool may_have_moved(const Model &before, const Feature &was, const Model &after, const Feature &is) {
    const auto a = was.params.find("attachment"), b = is.params.find("attachment");
    if ((a == was.params.end()) != (b == is.params.end()))
        return true;
    if (b == is.params.end())
        return false;
    const auto source = source_of(b->second);
    return json::write(a->second) != json::write(b->second) || (!source.empty() && has_changed(before, after, source));
}

void settle(const Model &before, Model &after) {
    for (auto &part : after.parts) {
        std::shared_ptr<Part> changed; // a copy, made for the first sketch that needs it
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            const auto &sketch = part->features[i];
            const auto attachment = sketch->params.find("attachment");
            if (sketch->type != "sketch" || attachment == sketch->params.end())
                continue;
            const auto source = source_of(attachment->second);
            if (source.empty() || !has_changed(before, after, source))
                continue;
            const bool lost = std::holds_alternative<std::string>(resolve(after, attachment->second));
            const bool knows = sketch->params.contains("lastPlane");
            if (lost == knows)
                continue;
            Feature copy = *sketch;
            if (lost) {
                const auto was = resolve(before, attachment->second);
                const auto *face = std::get_if<kernel::FlatFace>(&was);
                if (!face)
                    continue;
                copy.params.insert_or_assign("lastPlane", to_json(face->plane));
            } else {
                copy.params.erase("lastPlane");
            }
            if (!changed)
                changed = std::make_shared<Part>(*part);
            changed->features[i] = std::make_shared<const Feature>(std::move(copy));
        }
        if (changed)
            part = std::move(changed);
    }
    follow_sources(before, after);
}

} // namespace core::attach
