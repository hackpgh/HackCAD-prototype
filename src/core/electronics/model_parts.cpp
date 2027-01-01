/**
 * @file
 * From the bodies of a model to the parts and pins of its circuit.
 */
#include "core/electronics/model_parts.h"

#include "core/assembly/instances.h"
#include "core/bodies.h"
#include "core/electronics/boards.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/jumper.h"
#include "core/electronics/placed.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

std::string setting(const Feature &feature, const char *name) {
    const auto found = feature.params.find(name);
    const auto *text = found == feature.params.end() ? nullptr : found->second.as<std::string>();
    return text ? *text : std::string();
}

/** The body that a library part was joined to; empty for one that stands alone. */
std::string joined_to(const Feature &feature) {
    const auto joint = feature.params.find("joint");
    const auto *body = joint == feature.params.end() ? nullptr : joint->second.member("body");
    const auto *text = body ? body->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The feature with an ID, and the part of the project that has it. */
struct Found {
    const Feature *feature = nullptr;
    std::string part;
};
Found find_feature(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return {feature.get(), part->id};
    return {};
}

} // namespace

void adopt_parts(Model &model) {
    std::set<std::string, std::less<>> known;
    if (model.netlist)
        for (const auto &part : model.netlist->parts)
            known.insert(part.body);
    std::vector<std::pair<const Feature *, std::shared_ptr<const library::Part>>> fresh;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "library_part" && !feature->suppressed && !known.contains(feature->id))
                if (auto library = electronic_part(model, setting(*feature, "part")))
                    fresh.emplace_back(feature.get(), std::move(library));
    if (fresh.empty())
        return;
    auto netlist = netlist_to_change(model);
    const PinPlaces places(model);
    for (const auto &[feature, library] : fresh) {
        const auto waits = [&](const Part &part) { return part.body.empty() && part.library == library->id && places.layout_of(part.designator).empty(); };
        if (const auto drawn = std::ranges::find_if(netlist.parts, waits); drawn != netlist.parts.end()) {
            drawn->body = feature->id;
            continue;
        }
        if (netlist.parts.size() >= MOST_PARTS)
            break;
        const auto &electronic = *library->electronic;
        netlist.parts.push_back({.designator = free_for_part(model, netlist, electronic.prefix),
                                 .prefix = electronic.prefix,
                                 .library = library->id,
                                 .value = {},
                                 .pins = electronic.pins,
                                 .ratings = electronic.ratings,
                                 .body = feature->id,
                                 .unknown = {}});
    }
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
}

void forget_bodies(const Model &before, Model &model) {
    if (!model.netlist)
        return;
    std::vector<std::string> gone;
    for (const auto &part : model.netlist->parts)
        if (!part.body.empty() && !find_feature(model, part.body).feature && find_feature(before, part.body).feature)
            gone.push_back(part.designator);
    if (gone.empty())
        return;
    auto netlist = *model.netlist;
    for (const auto &designator : gone) {
        erase_part(netlist, designator);
        forget_part(model, netlist, designator);
    }
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
}

kernel::Vec3 PinPlaces::up(const std::string &pin) {
    const auto *part = m_model.netlist ? part_named(*m_model.netlist, designator_of(pin)) : nullptr;
    const auto library = part ? electronic_part(m_model, part->library) : nullptr;
    if (!library || !layout_of(part->designator).empty())
        return kernel::Vec3{0, 0, 1};
    const auto &ends = library->electronic->offboard;
    const auto end = std::ranges::find(ends, number_of_pin(pin), &library::WireEnd::pin);
    const auto stand = stand_of(*part);
    return kernel::turned_by(stand ? stand->at : kernel::Motion{}, {0, 0, end != ends.end() && end->at.z < 0 ? -1.0 : 1.0});
}

std::string PinPlaces::layout_of(const std::string &designator) const {
    for (const auto &layout : m_model.layouts)
        if (std::ranges::find(layout->placements, designator, &Placement::part) != layout->placements.end())
            return layout->id;
    return {};
}

std::optional<PinPlaces::Stand> PinPlaces::stand_of(const Part &part) {
    const auto known = m_stands.find(part.designator);
    if (known != m_stands.end())
        return known->second;
    std::optional<Stand> stand;
    if (const auto found = find_feature(m_model, part.body); !part.body.empty() && found.feature)
        if (const auto made = solid(m_model, part.body); made && *made && (**made)->copies && !(**made)->copies->empty())
            stand = Stand{.part = found.part, .host = joined_to(*found.feature), .at = (**made)->copies->front().at};
    return m_stands.emplace(part.designator, std::move(stand)).first->second;
}

std::optional<PinPlace> PinPlaces::of(const std::string &pin) {
    const auto *part = m_model.netlist ? part_named(*m_model.netlist, designator_of(pin)) : nullptr;
    const auto library = part ? electronic_part(m_model, part->library) : nullptr;
    if (!library)
        return std::nullopt;
    const auto &electronic = *library->electronic;
    const auto number = number_of_pin(pin);
    const auto pad = std::ranges::find(electronic.pads, number, &library::Pad::pin);
    for (const auto &layout : m_model.layouts) {
        const auto placement = std::ranges::find(layout->placements, part->designator, &Placement::part);
        if (placement == layout->placements.end())
            continue;
        if (!placement->spot || pad == electronic.pads.end())
            return std::nullopt;
        for (const auto &in : m_model.parts)
            for (const auto &feature : in->features)
                if (feature->type == "board" && setting(*feature, "layout") == layout->id) {
                    const auto at = on_board(*placement->spot, placement->rotation, pad->at);
                    return PinPlace{.part = in->id, .host = feature->id, .at = {at.x, at.y, placement->spot->top ? layout->board.thickness : 0}};
                }
        return std::nullopt;
    }
    const auto stand = stand_of(*part);
    if (!stand)
        return std::nullopt;
    kernel::Vec3 at;
    if (pad != electronic.pads.end())
        at = {pad->at.x, pad->at.y, 0};
    else if (const auto end = std::ranges::find(electronic.offboard, number, &library::WireEnd::pin); end != electronic.offboard.end())
        at = end->at;
    else
        return std::nullopt;
    return PinPlace{.part = stand->part, .host = stand->host, .at = kernel::applied(stand->at, at)};
}

kernel::Vec3 Stances::of(const PinPlace &place) const {
    const auto found = at.find(place.part);
    return found == at.end() ? place.at : kernel::applied(found->second, place.at);
}

kernel::Vec3 Stances::turned(const std::string &part, const kernel::Vec3 &way) const {
    const auto found = at.find(part);
    return found == at.end() ? way : kernel::turned_by(found->second, way);
}

std::string Stances::mover(const PinPlace &place) const {
    const auto found = paths.find(place.part);
    return found == paths.end() ? std::string() : found->second;
}

Stances stances(const Model &model) {
    Stances result;
    for (const auto &leaf : assembly::leaves(model))
        if (!leaf.missing && result.paths.try_emplace(leaf.instance->source, leaf.path).second)
            result.at.emplace(leaf.instance->source, leaf.at);
    return result;
}

} // namespace core::electronics
