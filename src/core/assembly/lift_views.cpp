#include "core/assembly/lift_views.h"

#include "core/assembly/lift_check.h"
#include "core/assembly/lists.h"
#include "core/library/spring.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;

/** `14 to 22 lb`, in the unit of the project. */
std::string range_text(double least, double most, core::Units units) {
    const auto text = [&](double kg) {
        const auto its = weight_text(kg, units);
        return its.substr(0, its.find(' '));
    };
    return text(least) + " to " + weight_text(most, units);
}

std::string name_of(Fit fit) {
    switch (fit) {
    case Fit::good:
        return "good";
    case Fit::rises:
        return "poor";
    case Fit::springs:
    case Fit::falls:
        return "bad";
    case Fit::none:
        break;
    }
    return "none";
}

/** What happens, in plain words (C3). */
std::string words_of(const LiftCheck &check) {
    const auto &what = check.lifted.first;
    switch (check.fit) {
    case Fit::good:
        return "Good match";
    case Fit::rises:
        return what + " is lighter than the spring range, so it would rise a little on its own.";
    case Fit::springs:
        return what + " is much lighter than the spring range, so it would spring up by itself.";
    case Fit::falls:
        return what + " is heavier than the spring range, so it may fall when you let go.";
    case Fit::none:
        break;
    }
    return check.problem;
}

/** A weight with as many decimals as it takes to stay on its side of both ends of the range. */
std::string told(const LiftCheck &check, double kg, core::Units units) {
    const double unit = units == core::Units::mm ? 1 : library::KG_PER_LB;
    for (const double step : {10.0, 100.0, 1000.0}) {
        const double rounded = std::round(kg / unit * step) / step;
        if (rounded > 0 && fit_of(rounded * unit, check.from, check.to) == fit_of(kg, check.from, check.to))
            return stock::decimals(rounded) + (units == core::Units::mm ? " kg" : " lb");
    }
    return weight_text(kg, units);
}

std::string weight_of_all(const LiftCheck &check, core::Units units) {
    if (!check.unknown.empty())
        return "weight unknown: " + listed(check.unknown);
    if (!check.known)
        return "weight unknown";
    const auto least = told(check, check.least, units), most = told(check, check.most, units);
    return least == most ? least : least.substr(0, least.find(' ')) + " to " + most;
}

json::Value suggested(const LiftCheck &check, core::Units units) {
    const auto &spring = *check.mechanism.spring;
    const auto weight = weight_of_all(check, units);
    json::Object all;
    if (!check.better) {
        all.emplace("words", json::Value{"No " + spring.kind + " in the library fits. Look for one with a stated range that includes " + weight +
                                         (spring.pieces == 2 ? " for a pair." : ".")});
        return {std::move(all)};
    }
    const auto &better = *check.better;
    const bool same = !spring.pattern.empty() && better.pattern == spring.pattern;
    all = {{"id", {better.id}}, {"size", {better.size}}, {"name", {better.name}}, {"keepsJoints", {same}}, {"example", {better.example}}};
    all.emplace("words", json::Value{"Use " + better.name + " (its range includes " + weight + ")"});
    if (!same)
        all.emplace("note", json::Value{"Its holes are in other places. It takes the place of the old one without joints: put it where it belongs and join it again."});
    return {std::move(all)};
}

/** What a member has to know of every result. */
json::Array notes_of(const LiftCheck &check) {
    const auto &spring = *check.mechanism.spring;
    json::Array all;
    if (spring.example)
        all.push_back({"This mechanism is an example with made-up figures, not a product. Use the range that the maker states for the mechanism that you buy."});
    all.push_back({"The weight is worked out from the drawing and average densities; real material differs. Weigh the real part before you trust the springs."});
    all.push_back({"What will stand on it later isn't counted, and neither are the mechanisms themselves, screws that aren't drawn, glue or finish."});
    for (const auto &note : check.lifted.notes)
        all.push_back({note});
    if (!check.left_out.empty())
        all.push_back({"Not counted, because only shown as a reference: " + listed(check.left_out) + "."});
    return all;
}

json::Value shown(const LiftCheck &check, core::Units units) {
    const auto &spring = *check.mechanism.spring;
    const auto number = check.lifted.lifters.size();
    json::Object all{{"instances", texts(check.instances)},
                     {"part", {check.part}},
                     {"name", {check.mechanism.name}},
                     {"kind", {spring.kind}},
                     {"example", {spring.example}},
                     {"source", {library::source_of(check.mechanism)}},
                     {"number", {static_cast<double>(number)}},
                     {"pieces", {static_cast<double>(spring.pieces)}},
                     {"lifts", {check.lifted.first}},
                     {"result", {name_of(check.fit)}},
                     {"words", {words_of(check)}},
                     {"range", {range_text(check.from, check.to, units)}},
                     {"from", {check.from}},
                     {"to", {check.to}},
                     {"weight", {weight_of_all(check, units)}},
                     {"rules", texts(spring.rules)},
                     {"notes", {notes_of(check)}},
                     {"unknown", texts(check.unknown)},
                     {"unknownParts", texts(check.unknown_sources)}};
    json::Array counted;
    for (const auto &one : check.counted) {
        const auto least = weight_text(one.least, units), most = weight_text(one.most, units);
        counted.push_back({json::Object{{"name", {one.name}},
                                        {"part", {one.source}},
                                        {"weight", {least == most ? least : least.substr(0, least.find(' ')) + " to " + most}},
                                        {"material", {one.made_of + (one.assumed ? " (the project's stock)" : "")}},
                                        {"partly", {one.partly}}}});
    }
    all.emplace("counted", json::Value{std::move(counted)});
    if (check.known) {
        all.emplace("least", json::Value{check.least});
        all.emplace("most", json::Value{check.most});
    }
    if (check.fit != Fit::none && check.fit != Fit::good)
        all.emplace("suggestion", suggested(check, units));
    return {std::move(all)};
}

json::Value lift_checks_view(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto found = lift_checks(model, args.member("choices"), stop);
    if (!found)
        return {};
    const auto *instance = args.member("instance");
    json::Array all;
    for (const auto &check : *found)
        if (!instance || std::ranges::find(check.instances, *instance->as<std::string>()) != check.instances.end())
            all.push_back(shown(check, model.units));
    return {json::Object{{"checks", {std::move(all)}}}};
}

} // namespace

std::vector<core::NamedView> lift_views() {
    return {{"lift_checks", [](const core::Session &session, const json::Value &args) { return lift_checks_view(*session.document().snapshot(), args, [] { return false; }); }, true}};
}

std::vector<core::ApartView> lift_apart_views() { return {{"lift_checks", &lift_checks_view}}; }

} // namespace assembly
