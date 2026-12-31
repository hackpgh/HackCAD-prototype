#include "core/assembly/placing_views.h"

#include "core/assembly/lists.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/mates.h"
#include "core/assembly/placing_rules.h"
#include "core/assembly/placing_states.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/session.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;

json::Value three(const kernel::Vec3 &way) { return {json::Array{{way.x}, {way.y}, {way.z}}}; }

/** What is wrong with a placing beside what it contradicts; empty when nothing is. */
std::string problem(const Model &model, const Placing &placing) {
    for (const auto &spot : placing.ends) {
        if (spot.end.state == "gone")
            return spot.called + " is no longer there, so this holds nothing. Pick something else.";
        if (!spot.end.state.empty())
            return spot_words(model, spot) + " is no longer there, so this holds the place where it was. Pick it again.";
    }
    if (placing.value && placing.value->formula) {
        const auto kind = placing.kind == Holds::angle ? core::params::Kind::angle : core::params::Kind::length;
        const auto now = core::params::field_value(core::params::Names(model), core::params::PROJECT, *placing.value->formula, kind);
        const auto *size = std::get_if<core::params::Quantity>(&now);
        if (!size || size->value != placing.value->value)
            return "It cannot follow its formula, so the last value stays.";
    }
    return {};
}

json::Value placements(const core::Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    std::map<std::string, Clash> clashes; // by the sub-assembly
    if (!model->placings.empty())
        for (const auto &parent : jointed(*model))
            if (auto clash = disagreement(*model, parent))
                clashes.emplace(parent, std::move(*clash));
    json::Array list;
    for (const auto &placing : model->placings) {
        auto its = shown(*model, *placing);
        if (const auto clash = clashes.find(placing->parent); clash != clashes.end())
            if (const auto against = against_one(*model, clash->second, placing->id); !against.ids.empty()) {
                its.insert_or_assign("problem", json::Value{"It contradicts " + against.words + ". Change or delete one of them."});
                its.emplace("conflicts", texts(against.ids));
            }
        list.push_back({std::move(its)});
    }
    json::Array stands;
    std::array<double, 3> totals{};
    for (const auto &stand : states(*model, text_in(args, "into"))) {
        ++totals.at(static_cast<std::size_t>(stand.state));
        json::Array ways;
        for (const auto &way : stand.ways) {
            json::Object one{{"name", {way.name}}, {"turns", {way.turns}}, {"way", three(way.way)}};
            if (way.turns)
                one.emplace("through", three(way.through));
            ways.push_back({std::move(one)});
        }
        stands.push_back({json::Object{
            {"instance", {stand.instance}}, {"state", {std::string(name_of(stand.state))}}, {"ways", {std::move(ways)}}, {"words", {words(stand)}}}});
    }
    return {json::Object{{"placings", {std::move(list)}},
                         {"states", {std::move(stands)}},
                         {"totals", {json::Object{{"placed", {totals[0]}}, {"partly", {totals[1]}}, {"free", {totals[2]}}}}}}};
}

} // namespace

json::Object shown(const Model &model, const Placing &placing) {
    json::Array ends;
    for (const auto &spot : placing.ends) {
        auto its = *to_json(spot.end).as<json::Object>();
        if (spot.opening)
            its.emplace("opening", json::Value{true});
        its.emplace("words", json::Value{spot_words(model, spot)});
        ends.push_back({std::move(its)});
    }
    json::Object its{{"id", {placing.id}},
                     {"kind", {std::string(name_of(placing.kind))}},
                     {"name", {short_words(model, placing)}},
                     {"words", {words(model, placing)}},
                     {"ends", {std::move(ends)}}};
    if (!placing.parent.empty())
        its.emplace("parent", json::Value{placing.parent});
    if (!placing.along.empty())
        its.emplace("along", json::Value{placing.along});
    if (placing.value) {
        its.emplace("value", json::Value{placing.value->value});
        if (placing.value->formula)
            its.emplace("formula", json::Value{core::params::formula_text(*placing.value->formula)});
    }
    if (const auto now = measured(model, placing))
        its.emplace("measured", json::Value{*now});
    if (placing.off)
        its.emplace("off", json::Value{true});
    if (auto wrong = problem(model, placing); !wrong.empty())
        its.emplace("problem", json::Value{std::move(wrong)});
    return its;
}

std::vector<core::NamedView> placing_views() { return {{"placements", &placements}}; }

} // namespace assembly
