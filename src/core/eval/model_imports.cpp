#include "core/eval/model_imports.h"

#include "core/eval/kept_mesh.h"
#include "core/eval/key.h"
#include "core/kernel/step.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_imports {
namespace {

const std::string &reference(const Step &step, const char *name) {
    static const std::string NONE;
    const auto found = step.references.find(name);
    return found == step.references.end() ? NONE : found->second;
}

double value(const Step &step, const std::string &name, double otherwise) {
    const auto found = step.values.find(name);
    return found == step.values.end() ? otherwise : found->second;
}

kernel::Motion motion_of(const Step &step) {
    kernel::Motion at;
    for (std::size_t i = 0; i < at.turn.size(); ++i)
        at.turn[i] = value(step, "at" + std::to_string(i), at.turn[i]);
    at.shift = {value(step, "at9", 0), value(step, "at10", 0), value(step, "at11", 0)};
    return at;
}

kernel::Failure gone(const Step &step, const char *what) {
    return {kernel::Error::bad_input, "The shape that came from " + reference(step, "file") + " is " + what +
                                          " in the project file. Import the file again."};
}

bool starts_with_import(const Body &body) { return !body.steps.empty() && body.steps.front().type == "import"; }

} // namespace

kernel::Result<Solid> import(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!step.data)
        return gone(step, "missing");
    // Finds a damaged file. It keeps nobody out who changes the checksum too: that is for kernel::kept_shape() to refuse.
    if (text_of(sha256(*step.data)) != reference(step, "data"))
        return gone(step, "damaged");
    const auto at = motion_of(step);
    if (reference(step, "kind") == "mesh") {
        const auto kept = mesh_from_text(*step.data);
        if (!kept)
            return gone(step, "damaged");
        const auto none = kernel::gathered({});
        if (!none)
            return none.failure();
        Solid solid{none->shape, {}};
        solid.mesh = std::make_shared<const kernel::Mesh>(drawn_mesh(*kept, value(step, "scale", 1), at));
        return solid;
    }
    const auto kept = kernel::kept_shape(*step.data);
    if (!kept)
        return gone(step, "damaged");
    auto made = kernel::placed(kept->shape, at);
    if (!made)
        return made.failure();
    Solid solid{made->shape, {}};
    // By the numbers of the faces in the kept shape, which are the same each time it is read.
    for (const auto &from : made->faces)
        solid.faces.push_back(from.empty() ? std::vector<std::string>{}
                                           : std::vector{step.id + "/face-" + std::to_string(from.front().number)});
    if (!kept->closed)
        solid.check = "It is a surface body, not a solid: its faces do not enclose a volume.";
    return solid;
}

void read_import(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    for (const char *name : {"file", "kind", "as", "name", "data"})
        if (const auto found = feature.params.find(name); found != feature.params.end())
            if (const auto *text = found->second.as<std::string>())
                step.references[name] = *text;
    if (const auto found = feature.params.find("scale"); found != feature.params.end())
        if (const auto *scale = found->second.as<double>())
            step.values["scale"] = *scale;
    if (const auto found = feature.params.find("at"); found != feature.params.end())
        if (const auto *numbers = found->second.as<json::Array>())
            for (std::size_t i = 0; i < numbers->size(); ++i)
                if (const auto *number = (*numbers)[i].as<double>())
                    step.values["at" + std::to_string(i)] = *number;
    if (const auto kept = model.geometry.find(reference(step, "data")); kept != model.geometry.end())
        step.data = kept->second;
    else
        step.problem = gone(step, "missing");
}

void place_import(Plan &plan, Step step, std::string_view part) {
    auto name = reference(step, "name");
    own_body(plan, std::move(step), part);
    plan.bodies.back().name = std::move(name);
}

bool is_reference(const Body &body) {
    return !body.steps.empty() && (body.steps.front().type == "import" || body.steps.front().type == "library_part") &&
           reference(body.steps.front(), "as") == "reference";
}

bool is_left_out(const Body &body) {
    if (is_reference(body))
        return true;
    if (body.steps.empty() || body.steps.front().type != "library_part")
        return false;
    const auto &first = body.steps.front();
    return reference(first, "as") == "footprint" || reference(first, "bought") == "yes";
}
bool is_mesh(const Body &body) { return starts_with_import(body) && reference(body.steps.front(), "kind") == "mesh"; }

std::optional<Placed> unchanged(const Body &body) {
    if (!starts_with_import(body) || body.steps.size() != 1 || is_mesh(body))
        return std::nullopt;
    return Placed{.data = reference(body.steps.front(), "data"), .at = motion_of(body.steps.front())};
}

} // namespace eval::model_imports
