/**
 * @file
 * The types of steps.
 */
#include "core/eval/steps.h"

#include "core/eval/plan.h"
#include "core/eval/model_holes.h"
#include "core/eval/model_rounds.h"
#include "core/eval/model_shapes.h"
#include "core/eval/model_steps.h"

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

} // namespace

const Registry &registry() {
    static const Registry types{
        {"extrude",
         {.version = 3,
          .evaluate = &model_steps::extrude,
          .sizes = {"width", "depth", "distance", "distance2", "offset"},
          .place = &model_steps::place_extrude,
          .read = &model_steps::read_extrude,
          .either_way = {"offset"}}},
        {"push_pull",
         {.version = 1,
          .evaluate = &model_steps::push_pull,
          .sizes = {"distance"},
          .place = &onto_body,
          .read = &model_steps::read_push_pull,
          .either_way = {"distance"}}},
        {"revolve",
         {.version = 1,
          .evaluate = &model_shapes::revolve,
          .sizes = {},
          .place = &model_steps::place_extrude,
          .read = &model_shapes::read_revolve,
          .either_way = {}}},
        {"sweep",
         {.version = 1,
          .evaluate = &model_shapes::sweep,
          .sizes = {"diameter"},
          .place = &model_steps::place_extrude,
          .read = &model_shapes::read_sweep,
          .either_way = {}}},
        {"loft",
         {.version = 1,
          .evaluate = &model_shapes::loft,
          .sizes = {},
          .place = &model_steps::place_extrude,
          .read = &model_shapes::read_loft,
          .either_way = {}}},
        {"hole",
         {.version = 1,
          .evaluate = &model_holes::hole,
          .sizes = {"diameter", "head", "headDepth", "depth", "length"},
          .place = &onto_body,
          .read = &model_holes::read_hole,
          .either_way = {}}},
        {"fillet",
         {.version = 1,
          .evaluate = &model_rounds::fillet,
          .sizes = model_rounds::size_names(),
          .place = &onto_body,
          .read = &model_rounds::read_rounds,
          .either_way = {}}},
        {"chamfer",
         {.version = 1,
          .evaluate = &model_rounds::chamfer,
          .sizes = model_rounds::size_names(),
          .place = &onto_body,
          .read = &model_rounds::read_rounds,
          .either_way = {}}}};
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
