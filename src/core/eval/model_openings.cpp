/**
 * @file
 * Diffusers (R-FEAT-033).
 */
#include "core/eval/model_openings.h"

#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/kernel/history.h"
#include "core/kernel/openings.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"
#include "core/naming/words.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace eval::model_openings {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

namespace {

/** The thickness and inset a diffuser starts with, and its material (R-FEAT-033 C3, C5). */
constexpr double THICKNESS = 1.2, INSET = 0.2;
constexpr const char *MATERIAL = "Translucent white";

/** The name of a face of the diffuser by what it was made from. */
std::string face_name(const From &one, const std::string &id) {
    switch (one.what) {
    case From::What::start: return id + "/outside";
    case From::What::end: return id + "/inside";
    case From::What::piece: return id + "/side" + std::to_string(one.number);
    case From::What::face: return id + "/wall" + std::to_string(one.number);
    default: return {};
    }
}

} // namespace

kernel::Result<Solid> diffuser(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto *solid = model_steps::solid_of(inputs, reference(step, "edgeBody"), reference(step, "edgeAfter"));
    if (!solid)
        return Failure{Error::lost_reference, "The body with the opening is not there."};
    const auto index = naming::Index::of(solid->shape, std::make_shared<const naming::FaceNames>(solid->faces));
    if (!index)
        return index.failure();
    const auto path = reference(step, "edge");
    const auto outcome = naming::resolve(*index, {kernel::Part::edge, path, {}, naming::Takes::several});
    if (!outcome)
        return outcome.failure();
    if (outcome->state == naming::Outcome::State::lost || outcome->numbers.empty())
        return Failure{Error::lost_reference, "The edge " + naming::words(kernel::Part::edge, path) + " is not there any longer."};
    const auto made = kernel::filled_opening(
        solid->shape, {.edge = outcome->numbers.front(), .thickness = value(step, "thickness", THICKNESS), .inset = value(step, "inset", INSET)});
    if (!made)
        return made.failure();
    naming::FaceNames names(made->faces.size());
    for (std::size_t i = 0; i < made->faces.size(); ++i)
        for (const auto &one : made->faces[i])
            if (auto name = face_name(one, step.id); !name.empty())
                names[i].push_back(std::move(name));
    return Solid{made->shape, std::move(names), solid->tolerance};
}

void read_diffuser(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view) {
    const auto &params = feature.params;
    const auto given = params.find("edge");
    const auto name = given == params.end() ? std::nullopt : core::attach::part_name_from(&given->second);
    if (!name)
        return refuse(step, Error::not_closed_opening, "Pick the edge of a closed opening.");
    step.references["edgeBody"] = name->feature;
    step.references["edge"] = name->path;
    // The opening is found as its body was where the diffuser is in the history, not as later steps left it.
    if (auto after = model_steps::last_before(plan, model, name->feature, feature); !after.empty()) {
        step.references["edgeAfter"] = after;
        step.after.push_back(std::move(after));
    } else {
        model_steps::use(step, plan, name->feature);
    }
    const auto *material = text_of(params, "material");
    step.references["material"] = material && !material->empty() ? *material : MATERIAL;
    if (!step.values.contains("thickness"))
        step.values["thickness"] = THICKNESS;
    if (!step.values.contains("inset"))
        step.values["inset"] = INSET;
}

void place_diffuser(Plan &plan, Step step, std::string_view part) {
    auto material = reference(step, "material");
    own_body(plan, std::move(step), part);
    plan.bodies.back().name = "Diffuser";
    plan.bodies.back().material = std::move(material);
}

} // namespace eval::model_openings
