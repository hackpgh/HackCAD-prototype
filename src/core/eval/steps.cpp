/**
 * @file
 * The types of steps.
 */
#include "core/eval/steps.h"

#include "core/eval/plan.h"
#include "core/features/extrude.h"

#include <exception>
#include <string>
#include <utility>
#include <vector>

namespace eval {
namespace {

Probe &probe() {
    static Probe set;
    return set;
}

/** The extrude of a rectangle with one corner in the origin. */
kernel::Result<Solid> extrude(const Inputs &inputs) {
    using kernel::Line;
    const auto &values = inputs.step.values;
    const double width = values.at("width"), depth = values.at("depth");
    const kernel::Outline outline{Line{{0, 0}, {width, 0}}, Line{{width, 0}, {width, depth}},
                                  Line{{width, depth}, {0, depth}}, Line{{0, depth}, {0, 0}}};
    auto made = features::evaluate({{outline, {}, {}}}, {values.at("distance")});
    if (!made)
        return made.failure();
    // Its caps are called after the region that was chosen in the sketch, its sides after the pieces of the outline.
    static const std::vector<std::vector<std::string>> pieces{{"line-1", "line-2", "line-3", "line-4"}};
    return Solid{made->shape, features::names(*made, inputs.step.id, naming::region(pieces.front()), pieces)};
}

} // namespace

const Registry &registry() {
    static const Registry types{
        {"extrude", {.version = 2, .evaluate = &extrude, .sizes = {"width", "depth", "distance"}, .place = &own_body}}};
    return types;
}

kernel::Result<Solid> run(const StepType &type, const Inputs &inputs, bool *probed) {
    if (probed)
        *probed = static_cast<bool>(probe());
    try {
        if (probe())
            if (auto failure = probe()(inputs.step))
                return std::move(*failure);
        if (probed)
            *probed = false;
        auto made = type.evaluate(inputs);
        if (!made)
            return made;
        auto solid = *made;
        const auto unnamed = naming::complete(solid.shape, inputs.step.id, solid.faces);
        if (!unnamed)
            return unnamed.failure();
        solid.unnamed = *unnamed;
        return solid;
    } catch (const std::exception &problem) {
        return kernel::Failure{kernel::Error::kernel_failure, std::string("The step stopped: ") + problem.what()};
    } catch (...) {
        return kernel::Failure{kernel::Error::kernel_failure, "The step stopped for an unknown reason."};
    }
}

void set_probe(Probe given) { probe() = std::move(given); }

} // namespace eval
