#include "core/attach/overlays.h"

#include "core/attach/attachment.h"
#include "core/attach/follow.h"
#include "core/attach/links.h"
#include "core/attach/projection.h"
#include "core/attach/sources.h"
#include "core/json.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

constexpr int ROUNDS = 16; // sketches that show each other's lines in a row; a damaged file may have them in a ring

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

kernel::Vec3 y_axis(const kernel::Plane &plane) {
    const auto &n = plane.normal, &x = plane.x_axis;
    return {n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
}

/** A whole number that was only just missed, so that a sketch on a parallel plane keeps its numbers. */
double tidy(double value) { return std::abs(value - std::round(value)) < 1e-12 ? std::round(value) + 0.0 : value; }

/** Whether a feature, or anything it is made from, may be different; the ID may name nothing. */
bool any_changed(const Model &before, const Model &after, const std::string &feature) {
    std::set<std::string> seen;
    std::vector<std::string> open{feature};
    while (!open.empty()) {
        const auto id = std::move(open.back());
        open.pop_back();
        if (!seen.insert(id).second)
            continue;
        if (has_changed(before, after, id))
            return true;
        const auto found = feature_of(after, id);
        for (const auto &part : after.parts)
            for (const auto &one : part->features)
                if (found && uses(*found, one->id))
                    open.push_back(one->id);
    }
    return false;
}

/** Whether the plane of a sketch may be another one. */
bool plane_changed(const Changes &changes, const Model &before, const Feature &was, const Model &after, const Feature &is) {
    if (may_have_moved(changes, before, was, after, is))
        return true;
    const auto attachment = is.params.find("attachment");
    if (attachment == is.params.end())
        return false;
    const auto *face = attachment->second.member("face");
    const auto *feature = face ? face->member("feature") : nullptr;
    return feature && feature->as<std::string>() && any_changed(before, after, *feature->as<std::string>());
}

/** Puts the overlays of one sketch where their sketches are now; whether anything in it changed. */
bool refresh(const Changes &changes, const Model &before, const Model &after, const Feature &feature, sketch::Sketch &sketch) {
    const auto was = feature_of(before, feature.id);
    const bool moved = was && plane_changed(changes, before, *was, after, feature);
    const auto source_moved = [&](const std::string &id, const Feature &is) {
        const auto then = feature_of(before, id);
        return !then || plane_changed(changes, before, *then, after, is);
    };
    bool changed = false;
    for (std::size_t i = 0; i < sketch.overlays.size(); ++i) {
        if (sketch.overlays[i].part)
            continue; // the shape of a library part follows nothing (R-LIB-019 C6)
        const auto id = sketch.overlays[i].sketch;
        const auto source = feature_of(after, id);
        const bool lost = !source || source->type != "sketch";
        auto &overlay = sketch.overlays[i];
        if (lost != overlay.lost) {
            if (const auto gone = lost ? feature_of(before, id) : nullptr)
                overlay.name = gone->name;
            overlay.lost = lost;
            changed = true;
        } else if (lost || (!moved && !any_changed(before, after, id) && !source_moved(id, *source))) {
            continue;
        }
        if (lost)
            continue;
        const auto read = sketch::from_json(source->params);
        const auto *drawing = std::get_if<sketch::Sketch>(&read);
        if (drawing)
            changed = sketch::put(sketch, overlay.id, sketch::shown(*drawing, seen_from(after, id, feature.id), overlay), &follow) != sketch::Put::same || changed;
    }
    return changed;
}

/** refresh() for every sketch that has overlays; whether any of them changed. */
bool follow_overlays(const Model &before, Model &after) {
    bool any = false;
    const Changes changes(before, after);
    for (auto &part : after.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            const auto feature = part->features[i];
            if (feature->type != "sketch" || !feature->params.contains("overlays") || !feature_of(before, feature->id))
                continue;
            auto read = sketch::from_json(feature->params);
            auto *sketch = std::get_if<sketch::Sketch>(&read);
            if (!sketch || !refresh(changes, before, after, *feature, *sketch))
                continue;
            put_drawing(part, i, *sketch);
            any = true;
        }
    return any;
}

} // namespace

sketch::Affine seen_from(const Model &model, const std::string &source, const std::string &open) {
    const auto from = place_of(model, *feature_of(model, source)).face.plane, to = place_of(model, *feature_of(model, open)).face.plane;
    const auto from_y = y_axis(from), to_y = y_axis(to);
    const kernel::Vec3 apart{from.origin.x - to.origin.x, from.origin.y - to.origin.y, from.origin.z - to.origin.z};
    return {tidy(dot(from.x_axis, to.x_axis)), tidy(dot(from_y, to.x_axis)), tidy(dot(from.x_axis, to_y)), tidy(dot(from_y, to_y)),
            {tidy(dot(apart, to.x_axis)), tidy(dot(apart, to_y))}};
}

void follow_all(const Model &before, Model &after) {
    follow_sources(before, after);
    auto was = before;
    for (int round = 0; round < ROUNDS; ++round) { // what follows a sketch may be shown, projected or linked in the next one
        const auto is = after;
        const bool linked = follow_links(was, after);
        if (!follow_overlays(was, after) && !linked)
            return;
        follow_sources(is, after);
        was = is;
    }
}

void mark_lost_overlays(Model &model) {
    for (auto &part : model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            const auto feature = part->features[i];
            if (feature->type != "sketch" || !feature->params.contains("overlays"))
                continue;
            auto read = sketch::from_json(feature->params);
            auto *sketch = std::get_if<sketch::Sketch>(&read);
            if (!sketch)
                continue;
            bool changed = false;
            for (auto &overlay : sketch->overlays) {
                const auto source = feature_of(model, overlay.sketch);
                if (overlay.part || overlay.lost || (source && source->type == "sketch"))
                    continue;
                overlay.lost = changed = true;
            }
            if (changed)
                put_drawing(part, i, *sketch);
        }
}

void name_overlays(const Model &model, sketch::Sketch &sketch) {
    for (auto &overlay : sketch.overlays)
        if (const auto source = overlay.lost || overlay.part ? nullptr : feature_of(model, overlay.sketch))
            overlay.name = source->name;
}

std::variant<sketch::Sketch, std::string> with_overlays_held(const sketch::Sketch &was, const sketch::Sketch &moved, bool mirrored) {
    if (was.overlays.empty())
        return moved;
    auto now = moved;
    for (std::size_t i = 0; i < now.entities.size(); ++i)
        if (now.entities[i].overlay)
            now.entities[i].numbers = was.entities[i].numbers;
    if (mirrored) // the move has swapped the ends of all arcs, also of those that stay
        for (auto &rule : now.constraints)
            for (auto &ref : rule.refs)
                if (const auto *entity = now.find(ref.entity); entity && entity->overlay && entity->kind == sketch::Kind::arc)
                    ref.spot = ref.spot == sketch::Spot::start ? sketch::Spot::end : ref.spot == sketch::Spot::end ? sketch::Spot::start : ref.spot;
    if (!has_rules_on_projected(now))
        return now;
    auto followed = follow(moved, now);
    if (!followed)
        return "The rules on a reference in this sketch do not allow it to be moved";
    return std::move(*followed);
}

} // namespace core::attach
