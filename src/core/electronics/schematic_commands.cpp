/**
 * @file
 * The commands of the schematic (R-ELEC-046 C4, C6, C7). They change where the symbols are and how they look, never what is connected.
 */
#include "core/electronics/boards.h"
#include "core/electronics/schematic.h"
#include "core/electronics/schematic_kept.h"
#include "core/electronics/schematic_maker.h"
#include "core/json_fields.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using namespace schematic;
using json_fields::text_of;
using Outcome = std::variant<Applied, Refusal>;

KeptSchematic kept_of(const Model &model) { return model.schematic ? *model.schematic : KeptSchematic{}; }

Outcome keep(const Model &before, KeptSchematic kept, std::string name) {
    Applied result{before, std::move(name)};
    result.model.schematic = std::make_shared<const KeptSchematic>(std::move(kept));
    return result;
}

Places places_in(const Drawing &drawing) {
    Places places;
    for (const auto &part : drawing.parts)
        places.emplace(part.designator, Kept{part.at, part.turn});
    return places;
}

/** Why the places of the symbols cannot be changed: there is no drawing, or it is one in rows. */
std::optional<Refusal> no_places(const Model &model) {
    if (!model.netlist || model.netlist->parts.empty())
        return Refusal{"The circuit has no parts yet."};
    if (model.netlist->parts.size() > MOST_ARRANGED)
        return Refusal{"This circuit has more than " + std::to_string(MOST_ARRANGED) + " parts, too many to arrange. Its symbols cannot be moved."};
    return std::nullopt;
}

/** Puts one symbol elsewhere. The others get the places they are drawn in, so that from now on none moves by itself. */
Outcome move_symbol(const Model &before, const json::Value &args) {
    if (auto refused = no_places(before))
        return *refused;
    const auto name = text_of(args, "part");
    const auto now = schematic_of(before, false, {});
    if (!now->problem.empty())
        return Refusal{now->problem};
    const auto part = std::ranges::find(now->parts, name, &DrawnPart::designator);
    if (part == now->parts.end())
        return project_commands::unknown("part", name);
    const auto at = symbol_place(*args.member("at"));
    if (!at)
        return Refusal{"The place of a symbol is two numbers."};
    const Kept wanted{.at = *at, .turn = int(json_fields::number_of(args, "turn", part->turn))};
    if (std::ranges::find(part->turns, wanted.turn) == part->turns.end())
        return Refusal{"The symbol of " + name + " cannot be drawn that way round, because its names would not have room."};
    auto wish = wish_of(before);
    wish.places = places_in(*now);
    wish.places[name] = wanted;
    const auto then = symbols_of(before, wish);
    const auto index = std::size_t(part - now->parts.begin());
    const auto &put = then.parts[index];
    const auto area = [&] {
        const int x = wanted.at.x - put.at.x, y = wanted.at.y - put.at.y;
        return Box{put.area.left + x, put.area.top + y, put.area.right + x, put.area.bottom + y};
    }();
    for (std::size_t other = 0; other < now->parts.size(); ++other)
        if (other != index && too_close(area, now->parts[other].area))
            return Refusal{"There is no room for " + name + " here, because " + now->parts[other].designator + " and its names need it."};
    auto kept = kept_of(before);
    kept.places = std::move(wish.places);
    return keep(before, std::move(kept), name);
}

Outcome tidy_schematic(const Model &before, const json::Value &) {
    if (auto refused = no_places(before))
        return *refused;
    const auto fresh = schematic_of(before, true, {});
    if (!fresh->problem.empty())
        return Refusal{fresh->problem};
    auto kept = kept_of(before);
    kept.places = places_in(*fresh);
    return keep(before, std::move(kept), "schematic");
}

Outcome set_symbol_style(const Model &before, const json::Value &args) {
    auto kept = kept_of(before);
    const bool iec = text_of(args, "style") == "iec";
    kept.iec = iec;
    return keep(before, std::move(kept), iec ? "IEC" : "ANSI");
}

} // namespace

std::vector<Command> schematic_commands() { return {{"move_symbol", &move_symbol}, {"tidy_schematic", &tidy_schematic}, {"set_symbol_style", &set_symbol_style}}; }

} // namespace core::electronics
