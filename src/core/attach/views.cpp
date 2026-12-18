#include "core/attach/views.h"

#include "core/attach/named_features.h"
#include "core/attach/offers.h"
#include "core/attach/repair.h"
#include "core/bodies.h"
#include "core/naming/words.h"
#include "core/sketch/args.h"
#include "core/sketch/sketch.h"
#include "core/sketch/views.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using sketch_args::problem;
using sketch_args::text;

} // namespace

json::Value read_sketch(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = text(args, "sketch");
    for (const auto &part : model->parts)
        for (const auto &feature : part->features) {
            if (feature->id != id || feature->type != "sketch")
                continue;
            const auto place = place_of(*model, *feature);
            json::Object result{{"id", {feature->id}},
                                {"name", {feature->name}},
                                {"part", {part->id}},
                                {"status", {std::string(place.lost ? "face lost" : "ok")}},
                                {"place", to_json(place.face.plane)},
                                {"width", {place.face.width}},
                                {"height", {place.face.height}}};
            for (const char *name : {"entities", "constraints", "attachment", "onto"})
                if (const auto found = feature->params.find(name); found != feature->params.end())
                    result.emplace(name, found->second);
            // The face it lies on as people call it, such as "Side 2" (R-SKT-047 C6).
            if (const auto found = feature->params.find("attachment"); found != feature->params.end())
                if (const auto *face = found->second.member("face"))
                    if (const auto *path = face->member("path"); path && path->as<std::string>())
                        result.emplace("face_words", json::Value{naming::words(kernel::Part::face, *path->as<std::string>())});
            if (const auto read = sketch::from_json(feature->params); std::holds_alternative<sketch::Sketch>(read)) {
                const auto &sketch = std::get<sketch::Sketch>(read);
                result.insert_or_assign("entities", sketch_views::drawn(sketch, nullptr));
                result.merge(sketch_views::facts_of(*model, sketch));
            }
            return {std::move(result)};
        }
    return problem("There is no sketch " + id + ".");
}

json::Value read_sketch_face(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &body = text(args, "body");
    const auto at = vector_from(args.member("at")), viewer = vector_from(args.member("viewer"));
    if (!at || !viewer)
        return problem("`at` and `viewer` must be three numbers each.");
    const auto made = shape(*model, body);
    if (!made)
        return problem("There is no body " + body + ".");
    if (!*made)
        return problem(made->failure().reason);
    const double number = *args.member("face")->as<double>();
    const auto faces = kernel::face_count(**made);
    if (number != std::floor(number) || number < 1 || number > faces)
        return problem("The body has no such face.");
    const auto face = static_cast<std::uint32_t>(number);
    const auto named = bodies_of(*model)(body);
    const auto name = named ? named->name_of(kernel::Part::face, face, body) : std::nullopt;
    if (!name)
        return problem("HackCAD cannot keep track of this face yet.");
    // Every body comes from the features of the project until library parts can be inserted.
    const auto found = offers(**made, face, *name, Made::here, *at, *viewer);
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
    // `sketch` gives the attachment of its sketch as it is written, and the place as the bodies on the screen have it.
    return {{"sketch", &read_sketch},
            {"sketch_face", &read_sketch_face, true},
            {"sketch_projection", &read_projection, true},
            {"repair", &read_repair, true},
            {"named_features", &read_named_features},
            {"feature_edges", &read_feature_edges, true}};
}

} // namespace core::attach
