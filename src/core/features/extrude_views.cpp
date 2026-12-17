#include "core/features/extrude_views.h"

#include "core/attach/body.h"
#include "core/bodies.h"
#include "core/kernel/face.h"
#include "core/session.h"
#include "core/sketch/args.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::extrude_views {
namespace {

using sketch_args::problem;
using sketch_args::text;

/** The name of a face that was clicked, and whether it is flat: a flat face is pushed or pulled, a round one too (R-FEAT-003). */
json::Value read_face_name(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &body = text(args, "body");
    const auto made = shape(*model, body);
    if (!made)
        return problem("There is no body " + body + ".");
    if (!*made)
        return problem(made->failure().reason);
    const double number = *args.member("face")->as<double>();
    if (number != std::floor(number) || number < 1 || number > kernel::face_count(**made))
        return problem("The body has no such face.");
    const auto face = static_cast<std::uint32_t>(number);
    const auto named = attach::bodies_of(*model)(body);
    const auto name = named ? named->name_of(kernel::Part::face, face, body) : std::nullopt;
    if (!name)
        return problem("HackCAD cannot keep track of this face yet.");
    return {json::Object{{"face", attach::to_json(*name)}, {"flat", {bool(kernel::flat_face(**made, face))}}}};
}

/** The other regions of a sketch of the same shape as one, largest first as the sketch lists them (R-FEAT-004 C1). */
json::Value read_matching(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = text(args, "sketch");
    for (const auto &part : model->parts)
        for (const auto &feature : part->features) {
            if (feature->id != id || feature->type != "sketch")
                continue;
            const auto read = sketch::from_json(feature->params);
            if (!std::holds_alternative<sketch::Sketch>(read))
                return problem("The sketch " + id + " cannot be read.");
            json::Array names;
            for (auto &name : sketch::matching(sketch::regions(std::get<sketch::Sketch>(read)), text(args, "region")))
                names.push_back({std::move(name)});
            return {json::Object{{"regions", {std::move(names)}}}};
        }
    return problem("There is no sketch " + id + ".");
}

} // namespace

std::vector<NamedView> views() { return {{"face_name", &read_face_name, true}, {"matching_regions", &read_matching}}; }

} // namespace core::extrude_views
