#include "core/assembly/meant.h"

#include "core/eval/model_footprints.h"
#include "core/eval/model_gears.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/features/hole_sizes.h"
#include "core/library/build.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using eval::model_steps::reference;

bool has_tag(const library::Part &part, std::string_view tag) { return std::ranges::find(part.tags, tag) != part.tags.end(); }

/** How deep a part is in an opening of its fit; 0 for one with room. */
double depth_of(features::Fit fit, double gap) { return std::max(0.0, -features::fitted(0, fit, gap) / 2); }

double number(const eval::Step &step, const char *name) {
    const auto found = step.values.find(name);
    return found == step.values.end() ? 0 : found->second;
}

/** The flat of a gear turns with the gear, while the shaft of its motor is drawn as it stands still: so its rim lies in the gear. */
double turned_flat(const eval::Step &step) {
    const double flat = step.type == eval::model_gears::GEAR ? number(step, "flat") : 0;
    return flat > 0 ? number(step, "bore") - flat : 0;
}

} // namespace

const MeantOverlaps::Bought &MeantOverlaps::bought(const std::string &body) {
    const auto [found, is_new] = known_.try_emplace(body);
    auto &one = found->second;
    if (!is_new)
        return one;
    const auto *its = eval::body_in(plan_, body);
    const auto *origin = its ? eval::model_footprints::origin_of(plan_, *its) : nullptr;
    if (!origin || origin->steps.empty())
        return one;
    const auto &step = origin->steps.front();
    const auto part = eval::model_library::part_of(step);
    if (!part)
        return one;
    one.part = reference(step, "part");
    one.size = reference(step, "size");
    one.screw = has_tag(*part, "screw");
    one.insert = has_tag(*part, "insert");
    one.pressed = std::ranges::any_of(part->footprint, [](const auto &cut) { return cut.fit == "press"; });
    if (one.insert) {
        const auto values = library::values_of(*part, one.size, eval::model_library::settings_of(step));
        if (const auto *all = std::get_if<0>(&values)) {
            const auto value = [&](const char *name) {
                const auto it = all->find(name);
                return it == all->end() ? 0.0 : it->second;
            };
            one.thread = value("d");
            one.outside = value("outside");
            one.hole = value("hole");
        }
    }
    return one;
}

void MeantOverlaps::of_steps(const PlacedBody &host, const PlacedBody &inside, std::vector<Meant> &all) {
    const auto *body = eval::body_in(plan_, host.body);
    if (!body)
        return;
    const auto &its = bought(inside.body);
    for (const auto &step : body->steps) {
        if (step.suppressed || step.problem)
            continue;
        if (!inside.owner.empty() && step.id == inside.owner)
            all.push_back({.why = "Screw of " + step.name, .depth = std::nullopt, .round = false});
        if (const auto fit = features::fit_named(reference(step, "fit")); fit) {
            const auto held = reference(step, "holds");
            const auto &named = bought(held);
            if (held == inside.body || (!its.part.empty() && named.part == its.part && named.size == its.size))
                if (const double depth = depth_of(*fit, number(step, "gap")) + turned_flat(step); depth > 0)
                    all.push_back({.why = std::string(features::label(*fit)) + " fit of " + step.name, .depth = depth, .round = false});
        }
        if (step.type == "footprint" && !its.part.empty() && reference(step, "part") == its.part && reference(step, "size") == its.size) {
            if (its.pressed)
                all.push_back({.why = std::string(features::label(features::Fit::press)) + " fit in " + host.name,
                               .depth = depth_of(features::Fit::press, number(step, "gap.press")),
                               .round = false});
            if (its.insert && its.outside > its.hole)
                all.push_back({.why = "Insert melted into " + host.name, .depth = (its.outside - its.hole) / 2, .round = true});
        }
        if (step.type != "hole")
            continue;
        const auto *size = features::hole_size(reference(step, "size"));
        if (!size)
            continue;
        if (size->insert && its.insert && std::abs(its.thread - size->nominal) < 0.01 && its.outside > size->clearance)
            all.push_back({.why = "Insert melted into " + step.name, .depth = (its.outside - size->clearance) / 2, .round = true});
        if (reference(step, "kind") == "tapped" && its.screw)
            all.push_back({.why = "Screw in the thread of " + step.name, .depth = (size->nominal - features::minor_diameter(*size)) / 2, .round = true});
    }
}

std::vector<Meant> MeantOverlaps::between(const PlacedBody &a, const PlacedBody &b) {
    std::vector<Meant> all;
    of_steps(a, b, all);
    of_steps(b, a, all);
    return all;
}

} // namespace assembly
