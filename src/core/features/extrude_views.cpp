#include "core/features/extrude_views.h"

#include "core/attach/body.h"
#include "core/kernel/face.h"
#include "core/session.h"
#include "core/sketch/args.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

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
    const auto clicked = attach::clicked_face(*model, text(args, "body"), *args.member("face")->as<double>());
    if (const auto *why = std::get_if<std::string>(&clicked))
        return problem(*why);
    const auto &[made, face, name] = std::get<attach::ClickedFace>(clicked);
    return {json::Object{{"face", attach::to_json(name)}, {"flat", {bool(kernel::flat_face(made, face))}}}};
}

/** The other regions of a sketch of the same shape as one, largest first as the sketch lists them (R-FEAT-004 C1). */
json::Value read_matching(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = text(args, "sketch");
    const auto sketch = sketch_args::find_sketch(*model, id).feature;
    if (!sketch)
        return problem("There is no sketch " + id + ".");
    const auto read = sketch::from_json(sketch->params);
    if (!std::holds_alternative<sketch::Sketch>(read))
        return problem("The sketch " + id + " cannot be read.");
    json::Array names;
    for (auto &name : sketch::matching(sketch::regions(std::get<sketch::Sketch>(read)), text(args, "region")))
        names.push_back({std::move(name)});
    return {json::Object{{"regions", {std::move(names)}}}};
}

} // namespace

std::vector<NamedView> views() { return {{"face_name", &read_face_name, true}, {"matching_regions", &read_matching}}; }

} // namespace core::extrude_views
