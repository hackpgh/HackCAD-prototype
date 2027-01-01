#include "core/assembly/part_weight.h"

#include "core/assembly/shelf_parts.h"
#include "core/command_support.h"
#include "core/json_fields.h"
#include "core/kernel/kernel.h"
#include "core/print/slots.h"
#include "core/stock/density.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using namespace core::command_support;
using core::Model;
using core::Refusal;

constexpr double MM3_PER_M3 = 1e9;
constexpr double SAME = 1e-6;          ///< Volumes that differ by less of themselves are the same: what rounding does.
constexpr double DENSEST = 25000;      ///< In kg/m³: no material is denser.
constexpr double HEAVIEST_PART = 1000; ///< In kg.

/** What a body is made of. */
struct Made {
    std::string name;           ///< Empty when nothing says it.
    double least = 0, most = 0; ///< In kg/m³; 0 when it is not known.
    bool printed = false, assumed = false;
};

Made made_of(const Model &model, const eval::Plan &plan, const core::Part &part, const PlacedBody &body) {
    if (body.process == "print") {
        const auto filament = core::print::filament_of(model, body.body);
        const auto *known = core::print::find_material(filament);
        const double density = known ? known->density * 1000 : 0;
        return {.name = filament, .least = density, .most = density, .printed = true};
    }
    const auto *planned = eval::body_in(plan, body.body);
    const bool not_of_stock = body.process == "bought" || body.process == "cast" || (planned && !planned->steps.empty() && planned->steps.front().type == "board");
    const auto &stock = part.stock ? part.stock : model.stock;
    if (not_of_stock || !stock)
        return {};
    Made made{.name = stock::entry_of(*stock).material, .assumed = !part.stock};
    if (const auto *density = stock::density_of(made.name)) {
        made.least = density->least;
        made.most = density->most;
    }
    return made;
}

/** The materials of some bodies, as `weight` keeps them. */
std::string materials_of(const Model &model, const eval::Plan &plan, const core::Part &part, const std::vector<const PlacedBody *> &bodies) {
    std::set<std::string> names;
    for (const auto *body : bodies)
        names.insert(made_of(model, plan, part, *body).name);
    std::string all;
    for (const auto &name : names)
        all += (all.empty() ? "" : " + ") + name;
    return all;
}

/** Nothing for a body without a solid, or one that cannot be measured. */
std::optional<kernel::Measures> size_of(const PlacedBody &body) {
    if (!body.solid)
        return std::nullopt;
    const auto size = kernel::measure(body.solid->shape);
    return size && size->volume > 0 ? std::optional(*size) : std::nullopt;
}

/** The volume of all of them; nothing when one has none that can be measured, such as a mesh. */
std::optional<double> volume_of(const std::vector<const PlacedBody *> &bodies) {
    double all = 0;
    for (const auto *body : bodies) {
        const auto size = size_of(*body);
        if (!size)
            return std::nullopt;
        all += size->volume;
    }
    return all;
}

/** Whether a body is there as its steps say, if only as a mesh. */
bool is_whole(const PlacedBody &body) { return body.trouble.empty() || (!body.solid && body.mesh); }

Weight in_trouble(std::string reason) { return {.made_of = {}, .trouble = std::move(reason)}; }

/** What was typed, when it still fits the part. */
std::optional<Weight> typed_weight(const core::Part &part, const std::string &materials, const std::vector<const PlacedBody *> &bodies) {
    if (!part.weight)
        return std::nullopt;
    const json::Value typed{*part.weight};
    const auto *material = typed.member("material");
    if (!material || !material->as<std::string>() || *material->as<std::string>() != materials)
        return in_trouble(part.name + " is of another material than when its weight was typed. Type it again.");
    const auto volume = volume_of(bodies);
    if (const double density = json_fields::number_of(typed, "density", 0); density > 0) {
        if (!volume)
            return in_trouble(part.name + " has no volume that can be measured. Weigh it and type its weight.");
        const double kg = *volume / MM3_PER_M3 * density;
        return Weight{.least = kg, .most = kg, .made_of = "typed density", .trouble = {}};
    }
    const double kg = json_fields::number_of(typed, "kg", 0), then = json_fields::number_of(typed, "volume", 0);
    if (!(kg > 0))
        return in_trouble("The weight of " + part.name + " could not be read. Type it again.");
    if (std::abs(volume.value_or(0) - then) > SAME * std::max(then, volume.value_or(0)))
        return in_trouble(part.name + " has changed since it was weighed. Weigh it again and type its weight.");
    return Weight{.least = kg, .most = kg, .made_of = "typed weight", .trouble = {}};
}

/** The bodies of a part in its own axes, without references. */
struct AtHome {
    PlacedParts all;
    std::vector<const PlacedBody *> bodies;
};
std::optional<AtHome> at_home(const Model &model, const core::Part &part) {
    auto alone = model; // as if it stood in the assembly once, whether or not it does
    alone.instances = {std::make_shared<const Instance>(Instance{.id = "inst-1", .name = part.name, .source = part.id})};
    auto all = placed_parts(alone, [] { return false; });
    if (!all)
        return std::nullopt;
    AtHome home{.all = *std::move(all), .bodies = {}};
    for (const auto &body : home.all.bodies)
        if (!body.reference)
            home.bodies.push_back(&body);
    return home;
}

Outcome set_weight(const Model &before, const json::Value &args) {
    const auto &id = text(args, "part");
    const auto part = part_with(before, id);
    if (!part)
        return core::project_commands::unknown("part", id);
    const auto *density = args.member("density"), *kg = args.member("kg"), *clear = args.member("clear");
    if ((density ? 1 : 0) + (kg ? 1 : 0) + (clear ? 1 : 0) != 1)
        return Refusal{"Give one of `density`, `kg` and `clear`."};
    core::Applied result{before, part->name};
    auto changed = *part;
    if (clear) {
        changed.weight = nullptr;
    } else {
        const double value = *(density ? density : kg)->as<double>();
        if (!(value > 0) || !(value <= (density ? DENSEST : HEAVIEST_PART)))
            return Refusal{density ? "A density has to be above 0 and at most 25,000 kg/m³." : "A weight has to be above 0 and at most 1,000 kg."};
        const auto home = at_home(before, *part);
        if (!home || home->bodies.empty())
            return Refusal{part->name + " has no shape to weigh."};
        for (const auto *body : home->bodies)
            if (!is_whole(*body))
                return Refusal{part->name + " is not as it should be: " + body->trouble};
        json::Object kept{{"material", {materials_of(before, home->all.plan, *part, home->bodies)}}};
        kept.emplace(density ? "density" : "kg", json::Value{value});
        const auto volume = volume_of(home->bodies);
        if (density && !volume)
            return Refusal{part->name + " has no volume that can be measured. Weigh it and type its weight."};
        if (kg && volume)
            kept.emplace("volume", json::Value{*volume});
        changed.weight = std::make_shared<const json::Object>(std::move(kept));
    }
    *std::ranges::find(result.model.parts, part) = std::make_shared<const core::Part>(std::move(changed));
    return result;
}

} // namespace

Weight weight_of(const Model &model, const eval::Plan &plan, const core::Part &part, const std::vector<const PlacedBody *> &bodies) {
    for (const auto *body : bodies)
        if (!is_whole(*body))
            return in_trouble(body->name + " could not be worked out: " + body->trouble);
    if (auto typed = typed_weight(part, materials_of(model, plan, part, bodies), bodies))
        return *std::move(typed);
    Weight all;
    std::set<std::string> names;
    for (const auto *body : bodies) {
        const auto made = made_of(model, plan, part, *body);
        if (!(made.least > 0))
            return {.made_of = made.name, .unknown = true, .trouble = {}};
        const auto size = size_of(*body);
        if (!size)
            return in_trouble(part.name + " has no volume that can be measured. Weigh it and type its weight.");
        // How full a print gets is chosen when it is sliced: at least its shell with a little inside, at most solid.
        all.least += (made.printed ? core::print::printed_volume(size->volume, size->surface) : size->volume) / MM3_PER_M3 * made.least;
        all.most += size->volume / MM3_PER_M3 * made.most;
        all.assumed = all.assumed || made.assumed;
        names.insert(made.printed ? "printed in " + made.name : made.name);
    }
    for (const auto &name : names)
        all.made_of += (all.made_of.empty() ? "" : ", ") + name;
    return all;
}

std::vector<core::Command> weight_commands() { return {{.name = "set_weight", .apply = set_weight, .needs_bodies = core::always_needs_bodies}}; }

} // namespace assembly
