#include "core/attach/placed_copy.h"

#include "core/attach/attachment.h"
#include "core/attach/projection.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/sketch/sizes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

sketch::Spot spot_from(const json::Value *value) {
    const auto *name = value ? value->as<std::string>() : nullptr;
    for (const auto spot : {sketch::Spot::start, sketch::Spot::end, sketch::Spot::center})
        if (name && *name == sketch::name_of(spot))
            return spot;
    return sketch::Spot::whole;
}

} // namespace

json::Value pair_of(const std::array<double, 2> &at) { return {json::Array{{at[0]}, {at[1]}}}; }

std::array<double, 2> pair_from(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != 2 || !(*list)[0].as<double>() || !(*list)[1].as<double>())
        return {0, 0};
    return {*(*list)[0].as<double>(), *(*list)[1].as<double>()};
}

std::variant<std::array<double, 2>, Refusal> anchor_in(const sketch::Sketch &source, const json::Value *anchor) {
    const auto *kind = anchor ? anchor->member("kind") : nullptr;
    const std::string said = kind && kind->as<std::string>() ? *kind->as<std::string>() : "origin";
    if (said == "origin")
        return sketch::origin_of(source);
    if (said == "outline")
        return sketch::outline_centre(source);
    const auto *entity = anchor->member("entity");
    const auto id = entity && entity->as<std::string>() ? *entity->as<std::string>() : std::string();
    const auto spot = said == "centre" ? sketch::Spot::center : spot_from(anchor->member("spot"));
    if (const auto at = sketch::position(source, {id, spot}))
        return *at;
    return Refusal{"`args.anchor` names no point of the sketch: " + id};
}

sketch::Placement placement_of(const json::Value &args, const std::array<double, 2> &anchor) {
    const auto *turns = args.member("rotation");
    const auto *mirrored = args.member("mirrored");
    return {anchor, pair_from(args.member("position")), turns && turns->as<double>() ? static_cast<int>(*turns->as<double>()) : 0,
            mirrored && mirrored->as<bool>() && *mirrored->as<bool>()};
}

json::Value placement_json(const json::Value &face, const json::Value *anchor, const sketch::Placement &placement) {
    json::Object where{{"kind", {std::string("origin")}}};
    if (anchor)
        if (const auto *fields = anchor->as<json::Object>())
            where = *fields;
    where.insert_or_assign("at", pair_of(placement.anchor));
    return {json::Object{{"face", face},
                         {"anchor", {std::move(where)}},
                         {"position", pair_of(placement.position)},
                         {"rotation", {static_cast<double>(placement.turns)}},
                         {"mirrored", {placement.mirrored}}}};
}

std::variant<sketch::Sketch, std::string> as_own(const sketch::Sketch &source) {
    auto own = sketch::without_overlays(source); // a reference stays with the sketch it helps in
    std::vector<std::string> projected;          // they become ordinary locked shapes (R-SKT-039 C8)
    for (const auto &entity : own.entities)
        if (entity.reference && (entity.source || entity.kind == sketch::Kind::line)) // a centre line has no source
            projected.push_back(entity.id);
    return projected.empty() ? own : break_link(own, projected);
}

namespace {

/** Whether a formula is worth in a part what a size of a sketch is now, so that putting it there changes nothing. */
bool holds(const params::Names &names, const std::string &part, const sketch::Sketch &drawing, const std::string &rule, const json::Value &formula) {
    const auto found = std::find_if(drawing.constraints.begin(), drawing.constraints.end(), [&](const auto &one) { return one.id == rule; });
    if (found == drawing.constraints.end() || !found->value)
        return true; // a field of a pattern, which has its own checks
    const bool turn = found->type == "angle";
    const auto value = params::field_value(names, part, formula, turn ? params::Kind::angle : params::Kind::length);
    const auto *worth = std::get_if<params::Quantity>(&value);
    return worth && std::abs(worth->value - std::abs(turn ? *found->value * 180 / std::numbers::pi : *found->value)) < 1e-6;
}

} // namespace

void give_sizes(Feature &copy, const sketch::Moved &made, const Sizes &sizes, const Model &model, const std::string &part) {
    const params::Names names(model);
    sketch_commands::Kept kept;
    for (const auto &[rule, formula] : sizes.formulas)
        if (!made.resized.contains(rule) && holds(names, part, made.sketch, rule, formula))
            kept.emplace(rule, formula);
    copy.tolerances = sizes.tolerances;
    std::erase_if(copy.tolerances, [&](const auto &one) { return made.resized.contains(one.first); });
    sketch_commands::keep_formulas(copy, made.sketch, kept);
}

} // namespace core::attach
