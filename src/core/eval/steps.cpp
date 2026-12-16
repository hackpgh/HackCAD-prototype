/**
 * @file
 * The types of steps.
 */
#include "core/eval/steps.h"

#include "core/attach/attachment.h"
#include "core/features/extrude.h"

#include <exception>
#include <utility>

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
    auto shape = features::evaluate({{outline, {}, {}}}, {values.at("distance")});
    if (!shape)
        return shape.failure();
    Solid made{*shape, {}};
    for (std::uint32_t i = 1, faces = kernel::face_count(*shape); i <= faces; ++i) {
        auto name = core::attach::name_of(*shape, inputs.step.id, i);
        made.faces.push_back(name ? std::move(name->path) : std::string());
    }
    return made;
}

} // namespace

const Registry &registry() {
    static const Registry types{{"extrude", {1, &extrude}}};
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
        return type.evaluate(inputs);
    } catch (const std::exception &problem) {
        return kernel::Failure{kernel::Error::kernel_failure, std::string("The step stopped: ") + problem.what()};
    } catch (...) {
        return kernel::Failure{kernel::Error::kernel_failure, "The step stopped for an unknown reason."};
    }
}

void set_probe(Probe given) { probe() = std::move(given); }

} // namespace eval
