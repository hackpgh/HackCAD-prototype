#include "core/eval/model_gears.h"

#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/features/fits.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_gears {

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::value;

namespace {

features::gear::Teeth teeth_of(const Step &step) {
    return {static_cast<int>(std::lround(value(step, "teeth"))), value(step, "module"), value(step, "angle", 20), value(step, "backlash")};
}

} // namespace

double printed_backlash(const core::Model &model, double module) {
    return std::min(features::gap_of(model, nullptr, features::Fit::running).value, module / 2);
}

features::gear::Teeth teeth_of(const core::Model &model, const core::Feature &gear) {
    const auto number = [&](const char *name, double otherwise) {
        const auto found = gear.params.find(name);
        const auto *given = found == gear.params.end() ? nullptr : found->second.as<double>();
        return given ? *given : otherwise;
    };
    const double module = number("module", 0);
    return {static_cast<int>(std::lround(number("teeth", 0))), module, number("angle", 20), number("backlash", printed_backlash(model, module))};
}

kernel::Result<Solid> gear(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto teeth = teeth_of(step);
    kernel::Profile profile{.outer = features::gear::outline(teeth), .holes = {}, .plane = {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}}};
    std::vector<std::vector<std::string>> pieces(1);
    for (std::size_t i = 0; i < profile.outer.size(); ++i)
        pieces.front().push_back("curve-" + std::to_string(i + 1));
    if (const double shaft = value(step, "bore"); shaft > 0) {
        const auto opening = [&](double size) { return features::fitted(size, features::Fit::press, value(step, "gap")); };
        const double flat = value(step, "flat");
        profile.holes.push_back(features::gear::bore(opening(shaft), flat > 0 ? opening(flat) : 0));
        auto &names = pieces.emplace_back();
        for (std::size_t i = 0; i < profile.holes.front().size(); ++i)
            names.push_back("bore-" + std::to_string(i + 1));
    }
    const auto made = features::evaluate({profile}, {value(step, "width")});
    if (!made)
        return made.failure();
    // The ends are named after no tooth: they are the same ends when the gear gets other teeth.
    return Solid{made->shape, features::names(*made, step.id, naming::region({"teeth"}), pieces)};
}

void read_gear(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view part) {
    step.references["process"] = "print";
    step.values.try_emplace("backlash", printed_backlash(model, value(step, "module")));
    if (const auto wrong = features::gear::problem_of(teeth_of(step)); !wrong.empty())
        return model_steps::refuse(step, Error::bad_input, wrong);
    if (value(step, "width") <= 0)
        return model_steps::refuse(step, Error::bad_input, "Enter a width");
    const double shaft = value(step, "bore"), flat = value(step, "flat");
    if (shaft <= 0)
        return;
    if (flat > 0 && (flat >= shaft || flat <= shaft / 2))
        return model_steps::refuse(step, Error::bad_input, "The flat of a shaft lies between its middle and its rim");
    if (shaft / 2 >= features::gear::root_radius(teeth_of(step)))
        return model_steps::refuse(step, Error::bad_input, "The shaft is thicker than the gear inside its teeth. Take more or larger teeth");
    model_steps::default_gap(step, model, part, features::Fit::press);
    step.references["fit"] = features::name(features::Fit::press);
    if (const auto *shafts = model_steps::text_of(feature.params, "holds"))
        step.references["holds"] = *shafts; // the overlap of a press fit is meant (assembly/meant.h)
}

} // namespace eval::model_gears
