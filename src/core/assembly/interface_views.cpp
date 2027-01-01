#include "core/assembly/interface_views.h"

#include "core/assembly/interfaces.h"
#include "core/assembly/mates.h"
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/features/fits.h"
#include "core/session.h"

#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;

std::string given(const json::Value &args, const char *name) {
    const auto *value = args.member(name);
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The joint that the arguments mean: it, or that of a step or a sketch. */
std::string joint_of(const Model &model, const json::Value &args) {
    if (auto mate = given(args, "mate"); !mate.empty())
        return mate;
    const auto feature = core::attach::feature_of(model, given(args, "feature"));
    if (!feature)
        return {};
    const auto joint = feature->params.find("joint");
    return feature->type == "interface" && joint != feature->params.end() && joint->second.as<std::string>() ? *joint->second.as<std::string>()
                                                                                                          : joint_of_sketch(*feature);
}

/** A part of the joint with the clearances for a cut in it; those of Press as what each side loses. */
json::Value side(const Model &model, const std::string &id) {
    for (const auto &part : model.parts) {
        if (part->id != id)
            continue;
        json::Object gaps;
        for (const auto fit : {features::Fit::clearance, features::Fit::running, features::Fit::slip, features::Fit::press}) {
            const auto gap = features::gap_of(model, part.get(), fit);
            gaps.emplace(std::string(features::name(fit)), json::Value{json::Object{{"perSide", {fit == features::Fit::press && gap.value != 0 ? -gap.value / 2 : gap.value}},
                                                                                     {"source", {gap.source}}}});
        }
        return {json::Object{{"id", {id}}, {"name", {part->name}}, {"fits", {std::move(gaps)}}}};
    }
    return {};
}

json::Value read_interface(const core::Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto id = joint_of(*model, args);
    const auto mate = id.empty() ? nullptr : find_mate(*model, id);
    if (!mate)
        return {json::Object{{"joint", json::Value()}}};
    json::Object its{{"joint", {id}}, {"name", {pair_words(*model, *mate)}}};
    const auto still = reached(*model, mate->parent, mate->still.place), moving = reached(*model, mate->parent, mate->moving.place);
    if (still)
        its.emplace("still", side(*model, still->instance->source));
    if (moving)
        its.emplace("moving", side(*model, moving->instance->source));
    const auto sketch = sketch_of_joint(*model, id);
    if (!sketch)
        return {std::move(its)};
    its.emplace("sketch", json::Value{sketch->id});
    if (const auto met = meeting_of(*model, *mate); const auto *why = std::get_if<std::string>(&met))
        its.emplace("problem", json::Value{*why});
    const auto main = main_of_sketch(*model, sketch->id);
    if (!main)
        return {std::move(its)};
    its.emplace("feature", json::Value{main->id});
    if (const auto others = other_steps(*model, main->id); !others.empty())
        its.emplace("other", json::Value{others.front()->id});
    for (const char *name : {"adds", "depth", "fit", "gap"})
        if (const auto value = main->params.find(name); value != main->params.end())
            its.emplace(name, value->second);
    for (const auto &[size, field] : {std::pair("depth", "depthFormula"), std::pair("gap", "gapFormula")})
        if (const auto kept = main->formulas.find(size); kept != main->formulas.end())
            if (const auto *typed = kept->second.member("formula"))
                its.emplace(field, *typed);
    return {std::move(its)};
}

} // namespace

std::vector<core::NamedView> interface_views() { return {{.name = "interface", .read = &read_interface, .needs_bodies = false}}; }

} // namespace assembly
