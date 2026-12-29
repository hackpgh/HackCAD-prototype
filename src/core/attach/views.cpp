#include "core/attach/views.h"

#include "core/attach/copies.h"
#include "core/attach/named_features.h"
#include "core/attach/offers.h"
#include "core/attach/overlay_commands.h"
#include "core/attach/overlays.h"
#include "core/attach/repair.h"
#include "core/attach/sketch_faces.h"
#include "core/bodies.h"
#include "core/naming/words.h"
#include "core/sketch/args.h"
#include "core/sketch/pattern_commands.h"
#include "core/sketch/sketch.h"
#include "core/sketch/views.h"

#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using sketch_args::problem;
using sketch_args::text;

/** The references of a sketch in their order, with the names of the sketches they show (R-SKT-041). */
json::Value overlays_of(const sketch::Sketch &sketch) {
    json::Array all;
    for (const auto &one : sketch.overlays) {
        json::Object shown{{"id", {one.id}},
                           {"name", {one.name}},
                           {"rotation", {static_cast<double>(one.turns)}},
                           {"mirrored", {one.mirrored}},
                           {"shift", {json::Array{{one.shift[0]}, {one.shift[1]}}}},
                           {"hidden", {one.hidden}},
                           {"lost", {one.lost}}};
        if (one.part)
            shown.emplace("part", sketch::to_json(*one.part));
        else
            shown.emplace("sketch", json::Value{one.sketch});
        all.push_back({std::move(shown)});
    }
    return {std::move(all)};
}

} // namespace

json::Value read_sketch(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = text(args, "sketch");
    const auto [feature, part] = sketch_args::find_sketch(*model, id);
    if (!feature)
        return problem("There is no sketch " + id + ".");
    const auto place = place_of(*model, *feature);
    json::Object result{{"id", {feature->id}},
                        {"name", {feature->name}},
                        {"part", {part->id}},
                        {"status", {std::string(place.lost ? "face lost" : "ok")}},
                        {"place", to_json(place.face.plane)},
                        {"width", {place.face.width}},
                        {"height", {place.face.height}}};
    for (const char *name : {"entities", "constraints", "attachment", "onto", "origin"})
        if (const auto found = feature->params.find(name); found != feature->params.end())
            result.emplace(name, found->second);
    // The face it lies on as people call it, such as "Side 2" (R-SKT-047 C6).
    if (const auto found = feature->params.find("attachment"); found != feature->params.end())
        if (const auto *face = found->second.member("face"))
            if (const auto *path = face->member("path"); path && path->as<std::string>())
                result.emplace("face_words", json::Value{naming::words(kernel::Part::face, *path->as<std::string>())});
    if (auto read = sketch::from_json(feature->params); std::holds_alternative<sketch::Sketch>(read)) {
        auto &sketch = std::get<sketch::Sketch>(read);
        if (!sketch.overlays.empty()) {
            name_overlays(*model, sketch);
            result.emplace("overlays", overlays_of(sketch));
        }
        result.insert_or_assign("entities", sketch_views::drawn(sketch, nullptr));
        result.merge(sketch_views::facts_of(*model, *feature, sketch));
        if (auto texts = sketch_views::texts_of(*model, *feature, part->id, sketch); !texts.empty())
            result.emplace("texts", std::move(texts));
        if (auto patterns = sketch_views::patterns_of(*model, *feature, part->id, sketch); !patterns.empty())
            result.emplace("patterns", std::move(patterns));
    }
    return {std::move(result)};
}

json::Value read_sketch_face(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto at = vector_from(args.member("at")), viewer = vector_from(args.member("viewer"));
    if (!at || !viewer)
        return problem("`at` and `viewer` must be three numbers each.");
    const auto clicked = clicked_face(*model, text(args, "body"), *args.member("face")->as<double>());
    if (const auto *why = std::get_if<std::string>(&clicked))
        return problem(*why);
    const auto &[made, face, name] = std::get<ClickedFace>(clicked);
    // Every body comes from the features of the project until library parts can be inserted.
    const auto found = offers(made, face, name, Made::here, *at, *viewer);
    if (!found)
        return problem(found.failure().reason);
    json::Array list;
    for (const auto &offer : found->list) {
        json::Object one{{"kind", {offer.kind}}, {"attachment", {offer.attachment}}, {"place", to_json(offer.plane)}};
        if (offer.onto)
            one.emplace("onto", to_json(*offer.onto));
        list.push_back({std::move(one)});
    }
    return {json::Object{{"fit", {std::string(name_of(found->fit))}}, {"offers", {std::move(list)}}}};
}

std::vector<NamedView> views() {
    // `sketch` gives the attachment of its sketch as it is written, and the place as its face was before the sketch (R-SKT-006 C1).
    return {{"sketch", &read_sketch},
            {"sketch_face", &read_sketch_face, true},
            {"sketch_projection", &read_projection, true},
            {"repair", &read_repair, true},
            {"named_features", &read_named_features},
            {"sketches", &read_sketches},
            {"sketch_overlay", &read_overlay, true},
            {"feature_edges", &read_feature_edges, true},
            {"sketch_faces", &read_sketch_faces, true}};
}

} // namespace core::attach
